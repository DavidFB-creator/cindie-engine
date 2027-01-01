/* What Android opens: the one of SDL, with the game in a single library. tools/android.py puts it in the package. */
package org.libsdl.app;

public class GameActivity extends SDLActivity {
    /** SDL goes inside the game, and not apart. */
    @Override
    protected String[] getLibraries() {
        return new String[] {"main"};
    }

    /** For tests: the options of a game, such as --shot, come with adb shell am start --esa options "--shot,seen.png". */
    @Override
    protected String[] getArguments() {
        String[] options = getIntent().getStringArrayExtra("options");
        return options != null ? options : new String[0];
    }
}
