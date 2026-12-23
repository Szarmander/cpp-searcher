package com.searcher.config;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.IOException;
import java.nio.file.Path;

import org.junit.jupiter.api.Disabled;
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
    @Disabled("TBD") // Remove after implementing
    void savesAndReloadsConfiguration(@TempDir Path tempDir) throws IOException {
        // TBD
        // Set custom host, port, SearchMode.REGEX, and both Windows & macOS-style paths ("C:\\Users\\docs", "/Users/jan/notes"), 
        // call save(), create a new ConfigManager on the same configFile, call load(), 
        // and assert all fields + path order match.
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void deduplicatesAndPreservesOrderOfPaths() {
        // TBD
        // Add "C:/docs", "/tmp/notes", and "  C:/docs  " (duplicate with spaces), verify getPaths() equals List.of("C:/docs", "/tmp/notes").
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void removesPathCorrectly() {
        // TBD
        // Add two paths, call removePath(...) on one, verify only the remaining path is in getPaths().
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void fallsBackToDefaultPortOnMalformedFile(@TempDir Path tempDir) throws IOException {
        // TBD
        // Write "server.port=invalid\n" (via Files.writeString(configFile, ...)), call load(), assert getPort() falls back to 8080.
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void throwsExceptionOnInvalidPort() {
        // TBD
        // Use assertThrows(IllegalArgumentException.class, () -> config.setPort(0)) and same for 70000.
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void fallsBackToDefaultModeWhenSetToNull() {
        // TBD
        // Call setDefaultMode(SearchMode.REGEX), then setDefaultMode(null), assert getDefaultMode() is SearchMode.BOTH.
    }
}
