package android.view;
/** Records the API 30+ system bar requests the activity makes. */
public class WindowInsetsController {
    /** Android's swipe-to-reveal transient bar behavior. */
    public static final int BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE = 2;
    /** Last behavior set, or -1 when never set. */
    public int Behavior = -1;
    /** Union of every inset mask hidden. */
    public int Hidden;
    /** Number of hide requests. */
    public int HideCalls;
    /** Mirrors the behavior setter. */
    public void setSystemBarsBehavior(int behavior) { Behavior = behavior; }
    /** Mirrors the hide request. */
    public void hide(int types) { Hidden |= types; HideCalls++; }
}
