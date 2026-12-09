package android.view;
/** Supplies Android's inset type masks. */
public final class WindowInsets {
    /** Inset type masks with Android's values. */
    public static final class Type {
        /** Status bar mask. */
        public static int statusBars() { return 1; }
        /** Navigation bar mask. */
        public static int navigationBars() { return 1 << 1; }
    }
}
