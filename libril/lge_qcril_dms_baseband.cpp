/*
 * KitKat QCRIL answers RIL_REQUEST_BASEBAND_VERSION through LG VSS.
 * CAF rild never creates the VSS client, so the VSS handler returns
 * Success with an empty string. Calling VSS init inside CAF rild
 * crashes: VSS binds qmi_client_send_msg_sync to libqmi_cci, but
 * QCRIL has already loaded libqcci_legacy with a different ABI.
 *
 * The same KK blob also has a DMS handler for request 51. Hash lookup
 * returns the first match, which is the VSS slot. Point that slot at
 * the DMS handler. DMS is the path IMEI already uses.
 *
 * Resolve the relocated request table from the loaded QCRIL ELF base.
 * Do not scan arbitrary /proc/self/maps ranges: some readable mappings
 * SIGBUS when touched. The table sits in writable .data, so patch the
 * handler pointer directly after the VSS/DMS pair is confirmed.
 */

#define LOG_TAG "RILC"

#include <dlfcn.h>
#include <stdint.h>
#include <string.h>
#include <utils/Log.h>

/* KK libril-qc-qmi-1.so md5 4c376cec13066214778962591c576880 */
static const uintptr_t kQcrilReq51TableVa = 0x4af0a0u;

struct qcril_reqlist {
    uint32_t instance;
    uint32_t request;
    void *handler;
    uint32_t extra;
};

static uintptr_t thumb_clear(void *addr)
{
    return (uintptr_t)addr & ~(uintptr_t)1;
}

static int handler_matches(void *have, void *want)
{
    return thumb_clear(have) == thumb_clear(want);
}

extern "C" void lge_qcril_redirect_baseband(void)
{
    static int done = 0;
    if (done) {
        return;
    }
    done = 1;

    void *handle = dlopen("libril-qc-qmi-1.so", RTLD_NOW | RTLD_NOLOAD);
    if (handle == NULL) {
        RLOGI("DMS baseband: QCRIL not loaded (%s)", dlerror());
        return;
    }

    void *vss = dlsym(handle, "qcril_qmi_lge_vss_request_baseband_version");
    void *dms = dlsym(handle, "qcril_qmi_nas_dms_request_baseband_version");
    if (vss == NULL || dms == NULL) {
        RLOGE("DMS baseband: handlers missing vss=%p dms=%p (%s)",
              vss, dms, dlerror());
        return;
    }

    Dl_info info;
    memset(&info, 0, sizeof(info));
    if (dladdr(vss, &info) == 0 || info.dli_fbase == NULL) {
        RLOGE("DMS baseband: dladdr failed for VSS handler");
        return;
    }

    uint8_t *base = (uint8_t *)info.dli_fbase;
    struct qcril_reqlist *first =
        (struct qcril_reqlist *)(base + kQcrilReq51TableVa);
    struct qcril_reqlist *second = first + 1;

    RLOGI("DMS baseband: VSS=%p DMS=%p fbase=%p table=%p "
          "slot0={%u,%u,%p,%u} slot1={%u,%u,%p,%u}",
          vss, dms, base, first,
          first->instance, first->request, first->handler, first->extra,
          second->instance, second->request, second->handler, second->extra);

    if (!handler_matches(first->handler, vss) ||
        !handler_matches(second->handler, dms)) {
        RLOGE("DMS baseband: request 51 VSS/DMS pair not found");
        return;
    }

    first->handler = dms;
    RLOGI("DMS baseband: request 51 redirected from VSS to DMS at %p", first);
}
