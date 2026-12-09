package com.helengine.android;

import android.app.NativeActivity;
import android.os.Build;
import android.os.Bundle;
import android.view.View;
import android.view.Window;
import android.view.WindowInsets;
import android.view.WindowInsetsController;

/** Keeps NativeActivity's Vulkan host and supplies Android audio-focus lifecycle callbacks. */
public final class HelengineActivity extends NativeActivity {
    /** Registers this app's JNI callbacks with its class loader before lifecycle listeners can invoke them. */
    static { System.loadLibrary("helengine_android"); }

    /** Controller is created before NativeActivity starts the native glue thread. */
    AndroidAudioFocus AudioFocus;
    /** Java lifecycle gate prevents a delayed native resume from requesting focus during suspension. */
    volatile boolean Resumed;

    /** Prepares the focus bridge before the native entry point creates the game host. */
    @Override protected void onCreate(Bundle savedInstanceState) {
        AudioFocus = new AndroidAudioFocus(this, this::nativeSetAudioFocusGranted);
        super.onCreate(savedInstanceState);
        hideSystemBars();
    }

    /** Makes focus requests eligible before NativeActivity delivers the resume command. */
    @Override protected void onResume() {
        synchronized (AudioFocus) { Resumed = true; }
        super.onResume();
        hideSystemBars();
    }

    /** Hides the bars again after a dialog, the notification shade or a swipe gave them back. */
    @Override public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) hideSystemBars();
    }

    /**
     * Shows the game without system bars: the status and navigation bars are hidden and only come back
     * transiently when the player swipes from a screen edge (immersive sticky).
     */
    @SuppressWarnings("deprecation")
    void hideSystemBars() {
        final Window window = getWindow();
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.R) {
            final WindowInsetsController controller = window.getInsetsController();
            if (controller == null) return;
            controller.setSystemBarsBehavior(WindowInsetsController.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE);
            controller.hide(WindowInsets.Type.statusBars() | WindowInsets.Type.navigationBars());
        } else {
            window.getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY
                | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION
                | View.SYSTEM_UI_FLAG_LAYOUT_STABLE | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN
                | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION);
        }
    }

    /** Mutes immediately on the UI thread before the native loop processes suspension. */
    @Override protected void onPause() {
        synchronized (AudioFocus) {
            Resumed = false;
            AudioFocus.setActive(false);
        }
        super.onPause();
    }

    /** Retires focus before NativeActivity waits for native resource destruction. */
    @Override protected void onDestroy() {
        synchronized (AudioFocus) {
            Resumed = false;
            AudioFocus.setActive(false);
        }
        super.onDestroy();
    }

    /** Called by the native engine thread only while a resumed host has a drawable window. */
    public void setGameAudioFocusActive(boolean active) {
        synchronized (AudioFocus) { AudioFocus.setActive(active && Resumed); }
    }

    /** Publishes memory pressure to the host queue; Vulkan cleanup never runs on the UI callback thread. */
    @Override public void onTrimMemory(int level) {
        super.onTrimMemory(level);
        if (AndroidMemoryTrimPolicy.shouldTrim(level)) nativeRequestMemoryTrim(level);
    }

    /** Requests deferred cleanup through a live-activity registration without storing a native Java-side pointer. */
    native void nativeRequestMemoryTrim(int level);

    /** Publishes a gate change through an activity-checked native registration, never a Java-stored native pointer. */
    native void nativeSetAudioFocusGranted(boolean granted);
}
