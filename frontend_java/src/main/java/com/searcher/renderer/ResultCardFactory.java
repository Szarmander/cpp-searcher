package com.searcher.renderer;

import com.searcher.model.ResultFilterManager;
import com.searcher.model.SearchMode;
import com.searcher.model.SearchResult;

public class ResultCardFactory {
    private ResultCardFactory() {
    }

    public static ResultCard create(SearchResult result, String query, SearchMode mode) {
        boolean isRegex = (mode == SearchMode.REGEX);
        String type = ResultFilterManager.resolveMatchType(result);

        return switch (type) {
            case "BOTH" -> new HybridResultCard(result, query, isRegex);
            case "CONTENT" -> new ContentResultCard(result, query, isRegex);
            default -> new PathResultCard(result, query, isRegex);
        };
    }
}
