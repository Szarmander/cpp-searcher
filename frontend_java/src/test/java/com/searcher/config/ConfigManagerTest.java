package com.searcher.config;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import com.searcher.model.SearchMode;

public class ConfigManagerTest {
    
    @Test
    void loadsDefaultValuesWhenFileDoesNotExist(@TempDir Path tempDir) throws IOException {
        // Arrange: Create a file path to config.properties and ConfigManager for it
        Path configFile = tempDir.resolve("config.properties");
        ConfigManager config = new ConfigManager(configFile);

        // Act: Load the configuration from non-existent file
        config.load();

        // Assert
        assertEquals("127.0.0.1", config.getHost());
        assertEquals(8080, config.getPort());
        assertEquals(SearchMode.BOTH, config.getDefaultMode());
        assertTrue(config.getPaths().isEmpty());
    }

    @Test
    void savesAndReloadsConfiguration(@TempDir Path tempDir) throws IOException {
        Path configFile = tempDir.resolve("config.properties");
        ConfigManager saved = new ConfigManager(configFile);
        saved.setHost("192.168.1.10");
        saved.setPort(9090);
        saved.setDefaultMode(SearchMode.REGEX);
        saved.addPath("C:\\Users\\docs");
        saved.addPath("/Users/jan/notes");

        saved.save();
        ConfigManager loaded = new ConfigManager(configFile);
        loaded.load();

        assertEquals("192.168.1.10", loaded.getHost());
        assertEquals(9090, loaded.getPort());
        assertEquals(SearchMode.REGEX, loaded.getDefaultMode());
        assertEquals(List.of("C:\\Users\\docs", "/Users/jan/notes"), loaded.getPaths());
    }

    @Test
    void deduplicatesAndPreservesOrderOfPaths() {
        ConfigManager config = new ConfigManager();

        config.addPath("C:/docs");
        config.addPath("/tmp/notes");
        config.addPath("  C:/docs  ");

        assertEquals(List.of("C:/docs", "/tmp/notes"), config.getPaths());
    }

    @Test
    void removesPathCorrectly() {
        ConfigManager config = new ConfigManager();
        config.addPath("C:/docs");
        config.addPath("/tmp/notes");

        config.removePath("C:/docs");

        assertEquals(List.of("/tmp/notes"), config.getPaths());
    }

    @Test
    void fallsBackToDefaultPortOnMalformedFile(@TempDir Path tempDir) throws IOException {
        Path configFile = tempDir.resolve("config.properties");
        Files.writeString(configFile, "server.port=invalid\n");
        ConfigManager config = new ConfigManager(configFile);
        config.setPort(9090);

        config.load();

        assertEquals(8080, config.getPort());
    }

    @Test
    void throwsExceptionOnInvalidPort() {
        ConfigManager config = new ConfigManager();

        assertThrows(IllegalArgumentException.class, () -> config.setPort(0));
        assertThrows(IllegalArgumentException.class, () -> config.setPort(70000));
        assertEquals(8080, config.getPort());
    }

    @Test
    void fallsBackToDefaultModeWhenSetToNull() {
        ConfigManager config = new ConfigManager();
        config.setDefaultMode(SearchMode.REGEX);

        config.setDefaultMode(null);

        assertEquals(SearchMode.BOTH, config.getDefaultMode());
    }
}
