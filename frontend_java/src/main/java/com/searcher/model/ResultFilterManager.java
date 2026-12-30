package com.searcher.model;

import java.util.*;

public class ResultFilterManager {
    private final List<SearchResult> allResults;
    private final Set<String> allowedExtensions;
    private final Set<String> allowedMatchTypes;

    public ResultFilterManager() {
        this.allResults = new ArrayList<>();
        this.allowedExtensions = new HashSet<>();
        this.allowedMatchTypes = new HashSet<>();
    }

    public void setResults(List<SearchResult> results) {
        allResults.clear();
        if (results != null) {
            allResults.addAll(results);
        }
    }

    public List<SearchResult> getAllResults() {
        return new ArrayList<>(this.allResults);
    }

    public Set<String> getAllowedExtensions() {
        return new HashSet<>(this.allowedExtensions);
    }

    public Set<String> getAllowedMatchTypes() {
        return new HashSet<>(this.allowedMatchTypes);
    }

    public List<String> getAvailableExtensions() {
        HashSet<String> uniqueExtensions = new HashSet<>();
        for (SearchResult result : this.allResults) {
            String ext = extractExtension(result.getFile());
            if (!ext.isEmpty()) {
                uniqueExtensions.add(ext);
            }
        }

        ArrayList<String> sorted = new ArrayList<>(uniqueExtensions);
        Collections.sort(sorted);
        return sorted;
    }

    public void toggleExtensionFilter(String extension) {
        String normalized = normalizeExtension(extension);
        if (normalized.isEmpty()) return;
        if (!allowedExtensions.add(normalized)) {
            allowedExtensions.remove(normalized);
        }
    }

    public void toggleMatchTypeFilter(String matchType) {
        if (matchType == null || matchType.isBlank()) {
            return;
        }

        String normalized = matchType.trim().toUpperCase(Locale.ROOT);
        if (!allowedMatchTypes.add(normalized)) {
            allowedMatchTypes.remove(normalized);
        }
    }

    public void clearFilters() {
        allowedExtensions.clear();
        allowedMatchTypes.clear();
    }

    public boolean hasActiveFilters() {
        return !allowedExtensions.isEmpty() || !allowedMatchTypes.isEmpty();
    }

    public List<SearchResult> getFilteredResults() {
        ArrayList<SearchResult> filtered = new ArrayList<>();
        for (SearchResult result : this.allResults) {
            if (matchesExtensionFilter(result) && matchesTypeFilter(result)) {
                filtered.add(result);
            }
        }

        return filtered;
    }

    private boolean matchesExtensionFilter(SearchResult result) {
        if (allowedExtensions.isEmpty()) return true;
        return allowedExtensions.contains(extractExtension(result.getFile()));
    }

    private boolean matchesTypeFilter(SearchResult result) {
        if (allowedMatchTypes.isEmpty()) return true;
        return allowedMatchTypes.contains(resolveMatchType(result));
    }

    public static String extractExtension(String filePath) {
        if (filePath == null || filePath.isBlank()) {
            return "";
        }

        int lastSlash = Math.max(filePath.lastIndexOf('/'), filePath.lastIndexOf('\\'));
        int lastDot = filePath.lastIndexOf('.');
        if (lastDot <= lastSlash || lastDot == filePath.length() - 1) {
            return "";
        }

        return filePath.substring(lastDot).toLowerCase(Locale.ROOT);
    }

    public static String normalizeExtension(String extension) {
        if (extension == null || extension.isBlank()) {
            return "";
        }

        String trimmed = extension.trim().toLowerCase(Locale.ROOT);
        return trimmed.startsWith(".") ? trimmed : "." + trimmed;
    }

    // Since server gives matchedType either PATH or CONTENT we need to evaluate if it's BOTH based on score,
    // score = 3 -> PATH, score = 2 -> CONTENT, score = 5 (3+2) -> BOTH
    public static String resolveMatchType(SearchResult result) {
        if (result == null) return "PATH";
        if (result.getScore() >= 5) return "BOTH";

        String type = result.getMatchType();
        return (type == null || type.isBlank()) ? "PATH" : type.trim().toUpperCase(Locale.ROOT);
    }

}
