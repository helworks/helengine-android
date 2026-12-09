package android.view;
/** Gives the activity a decor view and an insets controller that record its system bar requests. */
public class Window {
    /** Decor view receiving legacy flags. */
    public final View Decor = new View();
    /** Controller receiving API 30+ requests. */
    public final WindowInsetsController Controller = new WindowInsetsController();
    /** Mirrors Window.getDecorView. */
    public View getDecorView() { return Decor; }
    /** Mirrors Window.getInsetsController. */
    public WindowInsetsController getInsetsController() { return Controller; }
}
