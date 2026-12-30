package com.searcher.renderer;

import com.searcher.model.SearchResult;
import com.searcher.ui.IconFactory;
import javafx.scene.Node;

public class PathResultCard extends ResultCard {
    public PathResultCard(SearchResult result, String query, boolean isRegex) {
        super(result, query, isRegex);
    }

    @Override
    public String getCardType() {
        return "PATH";
    }

    @Override
    protected Node buildTypeIndicator() {
        return IconFactory.pathIcon();
    }

    @Override
    protected Node buildPathNode() {
        return HighlightHelper.buildHighlightedTextFlow(this.getDisplayPath(), this.getQuery(), this.isRegex(), "card-path-text", "card-path-match");
    }

    @Override
    protected Node buildExtraContent() {
        return null;
    }
}
