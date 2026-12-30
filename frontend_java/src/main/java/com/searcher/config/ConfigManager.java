package com.searcher.config;

import java.io.IOException;
import java.io.InputStream;
import java.io.OutputStream;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Collection;
import java.util.LinkedHashSet;
import java.util.List;
import java.util.Properties;
import java.util.Set;

import com.searcher.model.SearchMode;

public class ConfigManager {
    private static final String DEFAULT_HOST = "127.0.0.1";
    private static final int DEFAULT_PORT = 8080;
    private static final SearchMode DEFAULT_MODE = SearchMode.BOTH;
    private static final String KEY_HOST = "server.host";
    private static final String KEY_PORT = "server.port";
    private static final String KEY_MODE = "search.defaultMode";
    private static final String KEY_PATHS = "index.paths";
    private static final String KEY_ONBOARDING = "app.onboardingCompleted";
    private static final String PATH_SEPARATOR = "|";

    private final Path configPath;
    private String host;
    private int port;
    private SearchMode defaultMode;
    private final Set<String> paths;
    private boolean onboardingCompleted;

    public ConfigManager() {
        this(Path.of("config.properties"));
    }

    public ConfigManager(Path configPath) {
        this.configPath = configPath;
        this.host = DEFAULT_HOST;
        this.port = DEFAULT_PORT;
        this.defaultMode = DEFAULT_MODE;
        this.paths = new LinkedHashSet<>();
        this.onboardingCompleted = false;
    }

    // Loading server configuration from the file at configPath
    public void load() throws IOException {
        if (!Files.exists(configPath))
            return;

        Properties props = new Properties();
        try (InputStream in = Files.newInputStream(configPath)) {
            props.load(in);
        }

        // Assigning server host
        String loadedHost = props.getProperty(KEY_HOST, DEFAULT_HOST).trim();
        this.host = loadedHost.isEmpty() ? DEFAULT_HOST : loadedHost;

        // Assigning server port
        String portStr = props.getProperty(KEY_PORT);
        try {
            int parsedPort = Integer.parseInt(portStr != null ? portStr.trim() : "");

            // Validating the loaded port number
            this.port = (parsedPort >= 1 && parsedPort <= 65535) ? parsedPort : DEFAULT_PORT;
        } catch (NumberFormatException e) {
            this.port = DEFAULT_PORT;
        }

        // Assigning default search mode
        this.defaultMode = SearchMode.fromString(props.getProperty(KEY_MODE));

        // Iterating over loaded paths and assigning them
        this.paths.clear();
        String rawPaths = props.getProperty(KEY_PATHS, "");
        if (!rawPaths.isBlank()) {
            // Split function takes a regex as an argument! We escape OR by a double
            // backslash \\
            for (String entry : rawPaths.split("\\|")) {
                String trimmed = entry.trim();
                if (!trimmed.isEmpty()) {
                    this.paths.add(trimmed);
                }
            }
        }

        this.onboardingCompleted = Boolean.parseBoolean(props.getProperty(KEY_ONBOARDING, "false").trim());
    }

    // Saving the configuration to the file at configPath
    public void save() throws IOException {
        Properties props = new Properties();
        props.setProperty(KEY_HOST, this.host);
        props.setProperty(KEY_PORT, String.valueOf(this.port));
        props.setProperty(KEY_MODE, this.defaultMode.name());
        props.setProperty(KEY_PATHS, String.join(PATH_SEPARATOR, this.paths));
        props.setProperty(KEY_ONBOARDING, String.valueOf(this.onboardingCompleted));

        // If the config file does not have a parent directory, we create it
        if (configPath.getParent() != null) {
            Files.createDirectories(configPath.getParent());
        }

        try (OutputStream out = Files.newOutputStream(configPath)) {
            props.store(out, "Searcher Frontend Configuration");
        }
    }

    public String getHost() {
        return this.host;
    }

    public void setHost(String host) {
        if (host != null && !host.isBlank()) {
            this.host = host.trim();
        }
    }

    public int getPort() {
        return this.port;
    }

    public void setPort(int port) {
        if (port < 1 || port > 65535)
            throw new IllegalArgumentException("The server port number must be in range: [1, 65535]");
        this.port = port;
    }

    public SearchMode getDefaultMode() {
        return this.defaultMode;
    }

    public void setDefaultMode(SearchMode mode) {
        this.defaultMode = (mode == null) ? DEFAULT_MODE : mode;
    }

    public List<String> getPaths() {
        return new ArrayList<>(this.paths);
    }

    public void addPath(String path) {
        if (path != null && !path.isBlank())
            this.paths.add(path.trim());
    }

    public void removePath(String path) {
        if (path != null && !path.isBlank())
            this.paths.remove(path.trim());
    }

    public void setPaths(Collection<String> paths) {
        if (paths != null) {
            this.paths.clear();

            for (String entry : paths) {
                addPath(entry);
            }
        }
    }

    public boolean isOnboardingCompleted() {
        return this.onboardingCompleted;
    }

    public void setOnboardingCompleted(boolean onboardingCompleted) {
        this.onboardingCompleted = onboardingCompleted;
    }
}
