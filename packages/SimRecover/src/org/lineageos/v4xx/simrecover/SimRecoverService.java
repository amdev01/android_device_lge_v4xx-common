package org.lineageos.v4xx.simrecover;

import android.app.IntentService;
import android.app.Notification;
import android.app.PendingIntent;
import android.content.Context;
import android.content.Intent;
import android.os.SystemClock;
import android.telephony.TelephonyManager;

/**
 * Wait for the modem to settle, then prompt Recover SIM if the slot is still
 * empty. A short delay avoids a false prompt while a present SIM is loading.
 */
public class SimRecoverService extends IntentService {
    private static final int SETTLE_MS = 20000;

    public SimRecoverService() {
        super("SimRecoverService");
    }

    @Override
    protected void onHandleIntent(Intent intent) {
        SystemClock.sleep(SETTLE_MS);

        TelephonyManager tm = (TelephonyManager) getSystemService(
                Context.TELEPHONY_SERVICE);
        if (tm == null || tm.getPhoneType() == TelephonyManager.PHONE_TYPE_NONE) {
            return;
        }

        int simState = tm.getSimState();
        if (simState == TelephonyManager.SIM_STATE_READY) {
            SimRecoverReceiver.cancelNotification(this);
            return;
        }
        if (!SimRecoverReceiver.needsRecover(simState)) {
            return;
        }

        Intent launch = new Intent(this, RecoverActivity.class);
        launch.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK);
        PendingIntent pi = PendingIntent.getActivity(this, 0, launch,
                PendingIntent.FLAG_UPDATE_CURRENT);

        Notification notification = new Notification.Builder(this)
                .setSmallIcon(android.R.drawable.ic_dialog_alert)
                .setContentTitle(getString(R.string.notify_title))
                .setContentText(getString(R.string.notify_text))
                .setContentIntent(pi)
                .setAutoCancel(true)
                .build();

        android.app.NotificationManager nm =
                (android.app.NotificationManager) getSystemService(
                        Context.NOTIFICATION_SERVICE);
        if (nm != null) {
            nm.notify(SimRecoverReceiver.NOTE_ID, notification);
        }
    }
}
