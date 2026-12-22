package com.roundlink.dial;

import java.util.Calendar;
import java.util.Locale;

/** Decisions and wire values shared with the host tests. */
final class DialProtocol {
    enum Step { AUTO, SAVED, MANUAL }
    enum Action { SAVE, REQUEST, STOP }

    // Only called after checking all currently connected Wi-Fi networks.
    static Action afterMiss(Step step, int sdk, boolean onWifi) {
        if (step == Step.MANUAL) return Action.STOP;
        if (step == Step.AUTO && sdk >= 30 && onWifi) return Action.SAVE;
        return Action.REQUEST;
    }

    static boolean matches(String expected, String found) {
        return found != null && found.matches("DIAL-[A-F0-9]{4}") &&
            (expected.isEmpty() || expected.equals(found));
    }

    static int seconds(Calendar now) {
        return (now.get(Calendar.HOUR_OF_DAY)*60 + now.get(Calendar.MINUTE))*60 + now.get(Calendar.SECOND);
    }

    static String fix(float speed, long nanos, float accuracy, Calendar now) {
        return String.format(Locale.ROOT, "/fix?v=%.4f&t=%.3f&a=%.2f&m=%d",
            speed, nanos/1e9, accuracy, seconds(now)/60);
    }

    static int kmh(float speed) { return speed < 0.5f ? 0 : Math.round(speed*3.6f); }

    static String gpsProblem(long ageNanos, float accuracy, float speed) {
        if (ageNanos > 3000000000L) return "GPS 样本已过期，等待新定位";
        if (!Float.isFinite(accuracy) || accuracy <= 0) return "等待 GPS 报告定位精度";
        if (accuracy > 35) return "定位误差约 "+Math.round(accuracy)+" 米，需在 35 米以内";
        if (!Float.isFinite(speed) || speed < 0 || speed > 100) return "已定位，等待 GPS 提供有效速度";
        return null;
    }
}
