package com.searcher.renderer;

import javafx.scene.input.Clipboard;
import javafx.scene.input.ClipboardContent;

import java.awt.Desktop;
import java.io.File;
import java.io.IOException;
import java.util.Locale;

public class SystemFileOpener {
    // We use a private constructor, because this class is only a helper class with static methods
    private SystemFileOpener() {
    }

    public static boolean openFile(String filePath) {
        if (filePath == null || filePath.isBlank()) return false;
        File file = new File(filePath);
        if (!file.exists()) return false;

        runAsync(() -> {
            try {
                if (Desktop.isDesktopSupported() && Desktop.getDesktop().isSupported(Desktop.Action.OPEN)) {
                    Desktop.getDesktop().open(file);
                } else {
                    openFallback(file);
                }
            } catch (IOException e) {
                System.err.println("[SystemFileOpener] Failed to open file: " + e.getMessage());
            }
        });

        return true;
    }

    private static void openFallback(File file) throws IOException {
        String os = System.getProperty("os.name", "").toLowerCase(Locale.ROOT);
        if (os.contains("win")) {
            new ProcessBuilder("cmd", "/c", "start", "", file.getAbsolutePath()).start();
        } else if (os.contains("mac")) {
            new ProcessBuilder("open", file.getAbsolutePath()).start();
        } else {
            new ProcessBuilder("xdg-open", file.getAbsolutePath()).start();
        }
    }

    public static boolean showInFolder(String filePath) {
        if (filePath == null || filePath.isBlank()) return false;
        File file = new File(filePath);
        if (!file.exists()) return false;

        String os = System.getProperty("os.name", "").toLowerCase(Locale.ROOT);
        runAsync(() -> {
            try {
                if (os.contains("win")) {
                    String normalizedPath = file.toPath().toAbsolutePath().normalize().toString();
                    new ProcessBuilder("explorer.exe", "/select,", normalizedPath).start();
                } else if (os.contains("mac")) {
                    new ProcessBuilder("open", "-R", file.getAbsolutePath()).start();
                } else {
                    File parent = file.getParentFile();
                    if (parent != null && parent.exists()) {
                        new ProcessBuilder("xdg-open", parent.getAbsolutePath()).start();
                    }
                }
            } catch (IOException e) {
                System.err.println("[SystemFileOpener] Failed to reveal file: " + e.getMessage());
            }
        });

        return true;
    }

    public static void copyPathToClipboard(String filePath) {
        if (filePath == null || filePath.isBlank()) return;

        ClipboardContent content = new ClipboardContent();
        content.putString(filePath);
        Clipboard.getSystemClipboard().setContent(content);
    }

    private static void runAsync(Runnable action) {
        Thread thread = new Thread(action, "system-file-opener");
        thread.setDaemon(true);
        thread.start();
    }
}
