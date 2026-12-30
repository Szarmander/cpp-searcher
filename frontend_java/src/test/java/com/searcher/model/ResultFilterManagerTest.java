package com.searcher.model;

import org.junit.jupiter.api.BeforeEach;
import org.junit.jupiter.api.Test;

import java.util.List;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

public class ResultFilterManagerTest {
    private ResultFilterManager manager;

    @BeforeEach
    void setUp() {
        manager = new ResultFilterManager();
        manager.setResults(List.of(
                new SearchResult("C:/src/App.java", "PATH", 3, 0, ""),
                new SearchResult("C:/docs/notes.txt", "CONTENT", 2, 4,"hello world"),
                new SearchResult("C:/src/TcpClient.java", "CONTENT", 5, 12, "public class TcpClient"),
                new SearchResult("C:/my.folder/README", "PATH", 3, 0, "")
        ));
    }

    @Test
    void returnsAllResultsWhenNoFiltersActive() {
        assertFalse(manager.hasActiveFilters());
        assertEquals(4, manager.getFilteredResults().size());
    }

    @Test
    void extractsUniqueSortedExtensionsAndIgnoresFilesWithoutExtension() {
        List<String> extensions = manager.getAvailableExtensions();
        assertEquals(List.of(".java", ".txt"), extensions);
    }

    @Test
    void filtersByExtensionAndTogglesOff() {
        manager.toggleExtensionFilter(".java");
        assertTrue(manager.hasActiveFilters());
        assertEquals(2, manager.getFilteredResults().size());

        // Passing "java" without leading dot should be normalized to ".java" and toggle the filtering off
        manager.toggleExtensionFilter("java");
        assertFalse(manager.hasActiveFilters());
        assertEquals(4, manager.getFilteredResults().size());
    }

    @Test
    void filtersByMultipleExtensions() {
        manager.toggleExtensionFilter(".java");
        manager.toggleExtensionFilter(".txt");

        assertEquals(3, manager.getFilteredResults().size());
    }

    @Test
    void filtersByMatchTypeIncludingBoth() {
        manager.toggleMatchTypeFilter("BOTH");

        List<SearchResult> filtered = manager.getFilteredResults();
        assertEquals(1, filtered.size());
        assertEquals("C:/src/TcpClient.java", filtered.get(0).getFile());
    }

    @Test
    void combinesExtensionAndMatchTypeFilters() {
        manager.toggleExtensionFilter(".java");
        manager.toggleMatchTypeFilter("PATH");

        List<SearchResult> filtered = manager.getFilteredResults();
        assertEquals(1, filtered.size());
        assertEquals("C:/src/App.java", filtered.get(0).getFile());
    }

    @Test
    void clearFiltersRestoresAllResults() {
        manager.toggleExtensionFilter(".txt");
        manager.toggleMatchTypeFilter("CONTENT");
        assertEquals(1, manager.getFilteredResults().size());

        manager.clearFilters();
        assertFalse(manager.hasActiveFilters());
        assertEquals(4, manager.getFilteredResults().size());
    }

    @Test
    void resolvesMatchTypesAndExtractsExtensions() {
        assertEquals("BOTH", ResultFilterManager.resolveMatchType(new SearchResult("a.txt", "CONTENT", 5, 1, "x")));
        assertEquals("PATH", ResultFilterManager.resolveMatchType(null));
        assertEquals("", ResultFilterManager.extractExtension("C:/my.project/Makefile"));
        assertEquals(".cpp", ResultFilterManager.extractExtension("C:\\code\\Main.CPP"));
    }
}
