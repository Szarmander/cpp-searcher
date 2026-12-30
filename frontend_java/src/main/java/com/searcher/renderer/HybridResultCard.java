package com.searcher.renderer;

import com.searcher.model.SearchResult;
import com.searcher.ui.IconFactory;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.layout.HBox;

public class HybridResultCard extends ResultCard {
    public HybridResultCard(SearchResult result, String query, boolean isRegex) {
        super(result, query, isRegex);
    }

    @Override
    public String getCardType() {
        return "BOTH";
    }

    @Override
    protected Node buildTypeIndicator() {
        HBox indicator = new HBox(5, IconFactory.pathIcon(), IconFactory.contentIcon());
        indicator.setAlignment(Pos.CENTER_LEFT);
        if (this.getSearchResult().getLine() > 0) {
            indicator.getChildren().add(createLineLabel());
        }

        return indicator;
    }

    @Override
    protected Node buildPathNode() {
        return HighlightHelper.buildHighlightedTextFlow(getDisplayPath(), this.getQuery(), this.isRegex(), "card-path-text", "card-path-match");
    }

    @Override
    protected Node buildExtraContent() {
        return createSnippetBox();
    }
}
