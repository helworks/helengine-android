package android.view;
/** Records the legacy system UI flags the activity applies to its decor view. */
public class View {
    /** Android's sticky immersive flag. */
    public static final int SYSTEM_UI_FLAG_IMMERSIVE_STICKY = 0x00001000;
    /** Android's hide-status-bar flag. */
    public static final int SYSTEM_UI_FLAG_FULLSCREEN = 0x00000004;
    /** Android's hide-navigation-bar flag. */
    public static final int SYSTEM_UI_FLAG_HIDE_NAVIGATION = 0x00000002;
    /** Android's stable-layout flag. */
    public static final int SYSTEM_UI_FLAG_LAYOUT_STABLE = 0x00000100;
    /** Android's draw-behind-status-bar flag. */
    public static final int SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN = 0x00000400;
    /** Android's draw-behind-navigation-bar flag. */
    public static final int SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION = 0x00000200;
    /** Last flags applied. */
    public int SystemUiVisibility;
    /** Number of times flags were applied. */
    public int Applications;
    /** Mirrors the deprecated legacy API used below API 30. */
    @Deprecated public void setSystemUiVisibility(int visibility) { SystemUiVisibility = visibility; Applications++; }
}
