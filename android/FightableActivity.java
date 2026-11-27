package dogotrigger.fightable;

import android.app.Dialog;
import android.app.NativeActivity;
import android.os.Bundle;
import android.text.InputFilter;
import android.text.InputType;
import android.view.KeyEvent;
import android.view.View;
import android.view.WindowInsets;
import android.view.WindowManager;
import android.view.inputmethod.EditorInfo;
import android.widget.EditText;

import java.nio.charset.StandardCharsets;

public class FightableActivity extends NativeActivity {
    static {
        System.loadLibrary("fightable");
    }

    private Dialog textDialog;

    private static native void finishTextInput(long session, byte[] text, int cursor);
    private static native void updateSafeArea(int width, int height, int left, int top, int right, int bottom);
    private static native void setAudioForeground(boolean foreground);

    @Override
    protected void onCreate(Bundle state) {
        super.onCreate(state);
        View decor = getWindow().getDecorView();
        decor.setOnApplyWindowInsetsListener((view, insets) -> {
            publishSafeArea(view, insets);
            return view.onApplyWindowInsets(insets);
        });
        decor.addOnLayoutChangeListener((view, left, top, right, bottom,
                                         oldLeft, oldTop, oldRight, oldBottom) ->
                publishSafeArea(view, view.getRootWindowInsets()));
        decor.requestApplyInsets();
    }

    @Override
    public void onWindowFocusChanged(boolean hasFocus) {
        super.onWindowFocusChanged(hasFocus);
        if (hasFocus) getWindow().getDecorView().requestApplyInsets();
    }

    private void publishSafeArea(View view, WindowInsets insets) {
        if (insets == null || textDialog != null || view.getWidth() <= 0 || view.getHeight() <= 0) return;
        // Stable insets bound the system bars and exclude the software keyboard.
        updateSafeArea(view.getWidth(), view.getHeight(),
                Math.min(insets.getSystemWindowInsetLeft(), insets.getStableInsetLeft()),
                Math.min(insets.getSystemWindowInsetTop(), insets.getStableInsetTop()),
                Math.min(insets.getSystemWindowInsetRight(), insets.getStableInsetRight()),
                Math.min(insets.getSystemWindowInsetBottom(), insets.getStableInsetBottom()));
    }

    public void showTextInput(long session, byte[] initialText, byte[] restricted,
                              int cursor, int maxCharacters) {
        runOnUiThread(() -> {
            if (isFinishing() || isDestroyed()) {
                finishTextInput(session, initialText, cursor);
                return;
            }
            if (textDialog != null) textDialog.dismiss();

            String forbidden = new String(restricted, StandardCharsets.UTF_8);
            String initial = new String(initialText, StandardCharsets.UTF_8);
            Dialog dialog = new Dialog(this);
            EditText editor = new EditText(this) {
                @Override
                public boolean onKeyPreIme(int keyCode, KeyEvent event) {
                    if (keyCode == KeyEvent.KEYCODE_BACK) {
                        if (event.getAction() == KeyEvent.ACTION_UP && !event.isCanceled()) {
                            dialog.dismiss();
                        }
                        return true;
                    }
                    return super.onKeyPreIme(keyCode, event);
                }
            };

            editor.setSingleLine(true);
            editor.setInputType(InputType.TYPE_CLASS_TEXT | InputType.TYPE_TEXT_FLAG_NO_SUGGESTIONS);
            editor.setImeOptions(EditorInfo.IME_ACTION_DONE | EditorInfo.IME_FLAG_NO_EXTRACT_UI);
            editor.setFilters(new InputFilter[] {
                (source, start, end, dest, dstart, dend) -> {
                    int remaining = maxCharacters - Character.codePointCount(dest, 0, dstart)
                            - Character.codePointCount(dest, dend, dest.length());
                    StringBuilder filtered = new StringBuilder();
                    for (int i = start; i < end && remaining > 0;) {
                        int cp = Character.codePointAt(source, i);
                        i += Character.charCount(cp);
                        if (i > end) break;
                        if (cp != 0 && forbidden.indexOf(cp) == -1 && cp != '\n' && cp != '\r') {
                            filtered.appendCodePoint(cp);
                            remaining--;
                        }
                    }
                    if (filtered.toString().contentEquals(source.subSequence(start, end))) return null;
                    return filtered;
                }
            });
            editor.setText(initial);
            String text = editor.getText().toString();
            editor.setSelection(text.offsetByCodePoints(0,
                    Math.min(cursor, text.codePointCount(0, text.length()))));
            editor.setOnEditorActionListener((view, action, event) -> {
                if (action != EditorInfo.IME_ACTION_DONE) return false;
                dialog.dismiss();
                return true;
            });

            dialog.setContentView(editor);
            dialog.setOnDismissListener(unused -> {
                if (textDialog == dialog) {
                    textDialog = null;
                    getWindow().getDecorView().requestApplyInsets();
                }
                String result = editor.getText().toString();
                int selection = editor.getSelectionEnd();
                int position = selection < 0 ? result.codePointCount(0, result.length())
                        : result.codePointCount(0, selection);
                finishTextInput(session, result.getBytes(StandardCharsets.UTF_8), position);
            });
            textDialog = dialog;
            dialog.getWindow().setSoftInputMode(WindowManager.LayoutParams.SOFT_INPUT_STATE_ALWAYS_VISIBLE
                    | WindowManager.LayoutParams.SOFT_INPUT_ADJUST_RESIZE);
            editor.requestFocus();
            dialog.show();
            dialog.getWindow().setLayout(WindowManager.LayoutParams.MATCH_PARENT,
                    WindowManager.LayoutParams.WRAP_CONTENT);
        });
    }

    @Override
    protected void onResume() {
        super.onResume();
        setAudioForeground(true);
    }

    @Override
    protected void onPause() {
        setAudioForeground(false);
        if (textDialog != null) textDialog.dismiss();
        super.onPause();
    }
}
