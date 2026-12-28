package com.searcher.model;

import java.util.ArrayList;
import java.util.Collections;
import java.util.List;

public class SearchRequest {
    private final String action;
    private final String query;
    private final SearchMode mode;
    private final List<String> paths;

    private SearchRequest(String action, String query, SearchMode mode, List<String> paths) {
        this.action = action;
        this.query = query;
        this.mode = mode;

        if (paths == null)
            this.paths = null;
        else
            this.paths = new ArrayList<>(paths);
    }

    public static SearchRequest search(String query, SearchMode mode) {
        return new SearchRequest("search", query, mode, null);
    }

    public static SearchRequest status() {
        return new SearchRequest("status", null, null, null);
    }

    public static SearchRequest index(List<String> paths) {
        return new SearchRequest("index", null, null, paths);
    }

    public String getAction() {
        return this.action;
    }

    public String getQuery() {
        return this.query;
    }

    public SearchMode getMode() {
        return this.mode;
    }

    public List<String> getPaths() {
        if (this.paths == null)
            return Collections.emptyList();
        return Collections.unmodifiableList(this.paths);
    }
}
