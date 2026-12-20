package org.lineageos.v4xx.simrecover;

import android.app.NotificationManager;
import android.content.BroadcastReceiver;
import android.content.Context;
import android.content.Intent;
import android.os.SystemProperties;
import android.telephony.TelephonyManager;

/**
 * LTE v4xx tablets have no SIM card-detect line. After boot or a late insert
 * the modem can stay ABSENT until Recover SIM restarts the modem.
 */
public class SimRecoverReceiver extends BroadcastReceiver {
    static final int NOTE_ID = 4101;
    static final String ACTION_SIM_STATE_CHANGED =
            "android.intent.action.SIM_STATE_CHANGED";

    @Override
    public void onReceive(Context context, Intent intent) {
        if (intent == null || "true".equals(SystemProperties.get("ro.radio.noril"))) {
            return;
        }

        TelephonyManager tm = (TelephonyManager) context.getSystemService(
                Context.TELEPHONY_SERVICE);
        if (tm == null || tm.getPhoneType() == TelephonyManager.PHONE_TYPE_NONE) {
            return;
        }

        int simState = tm.getSimState();
        if (simState == TelephonyManager.SIM_STATE_READY) {
            cancelNotification(context);
            return;
        }
        if (!needsRecover(simState)) {
            return;
        }

        Intent check = new Intent(context, SimRecoverService.class);
        context.startService(check);
    }

    static boolean needsRecover(int simState) {
        return simState == TelephonyManager.SIM_STATE_ABSENT
                || simState == TelephonyManager.SIM_STATE_NOT_READY
                || simState == TelephonyManager.SIM_STATE_UNKNOWN;
    }

    static void cancelNotification(Context context) {
        NotificationManager nm = (NotificationManager) context.getSystemService(
                Context.NOTIFICATION_SERVICE);
        if (nm != null) {
            nm.cancel(NOTE_ID);
        }
    }
}
