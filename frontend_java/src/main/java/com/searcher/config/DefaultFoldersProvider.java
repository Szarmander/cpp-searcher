package com.searcher.config;

import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;
import java.util.Locale;

public class DefaultFoldersProvider {
    private DefaultFoldersProvider() {
    }

    public static List<String> getDefaultFolders() {
        String home = System.getProperty("user.home", "");
        String os = System.getProperty("os.name", "");
        if (home.isBlank()) {
            return List.of();
        }

        return getDefaultFolders(Path.of(home), os);
    }

    public static List<String> getDefaultFolders(Path userHome, String osName) {
        List<String> existing = new ArrayList<>();
        if (userHome == null || !Files.isDirectory(userHome)) {
            return existing;
        }

        for (String folderName : getFolderNamesForOs(osName)) {
            Path candidate = userHome.resolve(folderName);
            if (Files.isDirectory(candidate)) {
                existing.add(candidate.toAbsolutePath().toString());
            }
        }

        return existing;
    }

    public static List<String> getFolderNamesForOs(String osName) {
        String os = (osName == null) ? "" : osName.toLowerCase(Locale.ROOT);
        if (os.contains("mac")) {
            return List.of("Desktop", "Documents", "Downloads", "Pictures", "Music", "Movies");
        }

        return List.of("Desktop", "Documents", "Downloads", "Pictures", "Music", "Videos");
    }
}
