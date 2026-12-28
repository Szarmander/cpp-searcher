package com.searcher.model;

public enum SearchMode {
    PATH("Path"),
    CONTENT("Content"),
    REGEX("Regex"),
    BOTH("Both");

    private final String displayName;

    SearchMode(String displayName) {
        this.displayName = displayName;
    }

    public String getDisplayName() {
        return this.displayName;
    }

    public static SearchMode fromString(String value) {
        if (value == null)
            return BOTH;

        String normalized = value.trim().toLowerCase();
        if (normalized.equals("path"))
            return PATH;
        if (normalized.equals("content"))
            return CONTENT;
        if (normalized.equals("regex"))
            return REGEX;

        return BOTH;
    }

}
