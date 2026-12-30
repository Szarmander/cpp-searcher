package com.searcher.renderer;

import com.searcher.model.SearchResult;
import javafx.scene.Node;

public interface ResultCardView {
    SearchResult getSearchResult();
    String getCardType();
    Node asNode();
}
