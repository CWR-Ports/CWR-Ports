package com.cwr.poseidon;

import android.os.Bundle;

import org.libsdl.app.SDLActivity;

import java.io.File;
import java.io.FileWriter;
import java.io.PrintWriter;

public class PoseidonSDLActivity extends SDLActivity {
    public static final String EXTRA_ARGS = "com.cwr.poseidon.EXTRA_ARGS";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        final Thread.UncaughtExceptionHandler prev = Thread.getDefaultUncaughtExceptionHandler();
        Thread.setDefaultUncaughtExceptionHandler((thread, throwable) -> {
            try {
                File dir = new File(getFilesDir(), "Poseidon");
                if (!dir.exists()) {
                    dir.mkdirs();
                }
                File logFile = new File(dir, "java_crash.log");
                try (PrintWriter pw = new PrintWriter(new FileWriter(logFile, false))) {
                    pw.println("Thread: " + thread.getName());
                    throwable.printStackTrace(pw);
                }
            } catch (Exception ignored) {
            }
            if (prev != null) {
                prev.uncaughtException(thread, throwable);
            }
        });
        super.onCreate(savedInstanceState);
    }

    @Override
    protected String[] getArguments() {
        String[] extra = getIntent() != null ? getIntent().getStringArrayExtra(EXTRA_ARGS) : null;
        return extra != null ? extra : new String[0];
    }
}
