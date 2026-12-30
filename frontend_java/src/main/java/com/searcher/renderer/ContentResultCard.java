package com.searcher.renderer;

import com.searcher.model.SearchResult;
import com.searcher.ui.IconFactory;
import javafx.geometry.Pos;
import javafx.scene.Node;
import javafx.scene.control.Label;
import javafx.scene.layout.HBox;

public class ContentResultCard extends ResultCard {
    public ContentResultCard(SearchResult result, String query, boolean isRegex) {
        super(result, query, isRegex);
    }

    @Override
    public String getCardType() {
        return "CONTENT";
    }

    @Override
    protected Node buildTypeIndicator() {
        HBox indicator = new HBox(5, IconFactory.contentIcon());
        indicator.setAlignment(Pos.CENTER_LEFT);
        if (this.getSearchResult().getLine() > 0) {
            indicator.getChildren().add(createLineLabel());
        }

        return indicator;
    }

    @Override
    protected Node buildPathNode() {
        Label pathLabel = new Label(getDisplayPath());
        pathLabel.getStyleClass().add("card-path-text");
        return pathLabel;
    }

    @Override
    protected Node buildExtraContent() {
        return createSnippetBox();
    }

}
