package com.helengine.android;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

/** Verifies the production activity hides the system bars sticky-immersively on modern and legacy Android. */
public final class HelengineActivityImmersiveTests {
    /** Runs the API 30+ and API 26 scenarios. */
    public static void main(String[] args) {
        modernHidesStatusAndNavigationBars();
        legacyUsesStickyImmersiveFlags();
        System.out.println("Passed 2 Android immersive system bar scenarios.");
    }
    /** Fails explicitly even when JVM assertions are disabled. */
    static void require(boolean condition,String message) { if (!condition) throw new AssertionError(message); }
    /** API 30+: both bars hidden with swipe-to-reveal behaviour; re-hidden on resume and on regained focus only. */
    static void modernHidesStatusAndNavigationBars() {
        int saved = Build.VERSION.SDK_INT;
        try {
            Build.VERSION.SDK_INT = 35;
            HelengineActivity activity = new HelengineActivity();
            activity.onCreate(new Bundle());
            WindowInsetsController controller = activity.getWindow().getInsetsController();
            int bars = WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars();
            require(controller.Hidden == bars,"Status and navigation bars must both be hidden at creation.");
            require(controller.Behavior == WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE,"Bars must only come back transiently on a swipe.");
            require(activity.getWindow().getDecorView().Applications == 0,"API 30+ must not fall back to legacy flags.");
            int calls = controller.HideCalls;
            activity.onResume();
            require(controller.HideCalls == calls + 1,"Resume must hide the bars again.");
            activity.onWindowFocusChanged(false);
            require(controller.HideCalls == calls + 1,"Losing focus must not touch the bars.");
            activity.onWindowFocusChanged(true);
            require(controller.HideCalls == calls + 2,"Regaining focus must hide bars a dialog or swipe brought back.");
        } finally { Build.VERSION.SDK_INT = saved; }
    }
    /** API 26-29: the legacy sticky immersive, fullscreen and hidden-navigation flags. */
    @SuppressWarnings("deprecation")
    static void legacyUsesStickyImmersiveFlags() {
        int saved = Build.VERSION.SDK_INT;
        try {
            Build.VERSION.SDK_INT = 26;
            HelengineActivity activity = new HelengineActivity();
            activity.onCreate(new Bundle());
            int flags = activity.getWindow().getDecorView().SystemUiVisibility;
            int required = View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION;
            require((flags & required) == required,"Legacy Android must request sticky immersive with both bars hidden.");
            require(activity.getWindow().getInsetsController().HideCalls == 0,"Legacy Android must not call the API 30 controller.");
            activity.onWindowFocusChanged(true);
            require(activity.getWindow().getDecorView().Applications == 2,"Regaining focus must reapply the legacy flags.");
        } finally { Build.VERSION.SDK_INT = saved; }
    }
}
