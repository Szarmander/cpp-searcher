package com.searcher.renderer;

import com.searcher.model.SearchResult;
import com.searcher.ui.IconFactory;
import javafx.animation.PauseTransition;
import javafx.geometry.Pos;
import javafx.scene.Cursor;
import javafx.scene.Node;
import javafx.scene.control.Button;
import javafx.scene.control.Label;
import javafx.scene.control.Tooltip;
import javafx.scene.layout.HBox;
import javafx.scene.layout.Priority;
import javafx.scene.layout.Region;
import javafx.scene.layout.VBox;
import javafx.scene.text.TextFlow;
import javafx.util.Duration;

import java.nio.file.Path;

public abstract class ResultCard extends VBox implements ResultCardView {
    private final SearchResult result;
    private final String query;
    private final boolean isRegex;

    @Override
    public Node asNode() {
        return this;
    }

    @Override
    public SearchResult getSearchResult() {
        return this.result;
    }

    protected String getQuery() {
        return this.query;
    }

    protected boolean isRegex() {
        return this.isRegex;
    }

    protected ResultCard(SearchResult result, String query, boolean isRegex) {
        this.result = result;
        this.query = (query == null) ? "" : query;
        this.isRegex = isRegex;

        getStyleClass().add("result-card");
        buildLayout();
    }

    private void buildLayout() {
        // Header row: file name + polymorphic type indicator + Open and Show in Folder buttons
        Label fileNameLabel = new Label(extractFileName(result.getFile()));
        fileNameLabel.getStyleClass().add("card-title");

        Node indicator = buildTypeIndicator();

        Region spacer = new Region();
        HBox.setHgrow(spacer, Priority.ALWAYS);

        Button openBtn = new Button("Open", IconFactory.openIcon());
        openBtn.getStyleClass().add("card-action-btn");
        openBtn.setOnAction(e -> SystemFileOpener.openFile(result.getFile()));

        Button folderBtn = new Button("Show in Folder", IconFactory.folderIcon());
        folderBtn.getStyleClass().add("card-action-btn");
        folderBtn.setOnAction(e -> SystemFileOpener.showInFolder(result.getFile()));

        HBox headerRow = new HBox(8, fileNameLabel, indicator, spacer, openBtn, folderBtn);
        headerRow.setAlignment(Pos.CENTER_LEFT);
        getChildren().add(headerRow);

        // Clickable path row (for copying to clipboard)
        Node pathContent = buildPathNode();
        Label copiedBadge = new Label("Copied!");
        copiedBadge.getStyleClass().add("copied-badge");
        copiedBadge.setVisible(false);
        copiedBadge.setManaged(false);

        HBox pathRow = new HBox(8, pathContent, copiedBadge);
        pathRow.setAlignment(Pos.CENTER_LEFT);
        pathRow.setCursor(Cursor.HAND);
        pathRow.getStyleClass().add("card-path-row");
        Tooltip.install(pathRow, new Tooltip("Click to copy path:\n" + result.getFile()));

        PauseTransition hideCopied = new PauseTransition(Duration.millis(1200));
        hideCopied.setOnFinished(e -> {
            copiedBadge.setVisible(false);
            copiedBadge.setManaged(false);
        });

        pathRow.setOnMouseClicked(e -> {
            SystemFileOpener.copyPathToClipboard(result.getFile());
            copiedBadge.setVisible(true);
            copiedBadge.setManaged(true);
            hideCopied.playFromStart();
            e.consume();
        });
        getChildren().add(pathRow);

        // Optional extra content - snippet box for Content & Hybrid (Both) cards
        Node extra = buildExtraContent();
        if (extra != null) {
            getChildren().add(extra);
        }

        // Double-click anywhere on the card to open the file
        setOnMouseClicked(e -> {
            if (e.getClickCount() == 2) {
                SystemFileOpener.openFile(result.getFile());
            }
        });
    }

    // Abstract hooks to be implemented by subclasses
    protected abstract Node buildTypeIndicator();

    protected abstract Node buildPathNode();

    protected abstract Node buildExtraContent();

    // Helper methods
    private static String extractFileName(String filePath) {
        if (filePath == null || filePath.isBlank()) {
            return "(unknown)";
        }
        try {
            Path p = Path.of(filePath);
            return (p.getFileName() != null) ? p.getFileName().toString() : filePath;
        } catch (Exception e) {
            return filePath;
        }
    }

    // Helper methods below are shared by subclasses
    protected Node createSnippetBox() {
        String preview = result.getPreview();
        if (preview == null || preview.isBlank()) return null;

        TextFlow snippetFlow = HighlightHelper.buildHighlightedTextFlow(preview, query, false, "snippet-text", "snippet-match");
        VBox box = new VBox(snippetFlow);
        box.getStyleClass().add("card-snippet-box");
        return box;
    }

    protected Label createLineLabel() {
        Label label = new Label("Line " + result.getLine());
        label.getStyleClass().add("card-line-label");
        return label;
    }

    protected String getDisplayPath() {
        String full = result.getFile();
        if (full == null || full.length() <= 68) {
            return (full == null) ? "" : full;
        }

        String normalized = full.replace("\\", "/");
        int firstSlash = normalized.indexOf("/");
        int lastSlash = normalized.lastIndexOf("/");
        if (firstSlash > 0 && lastSlash > firstSlash) {
            String prefix = normalized.substring(0, firstSlash + 1);
            String fileName = normalized.substring(lastSlash + 1);
            return prefix + ".../" + fileName;
        }

        return "..." + normalized.substring(normalized.length() - 65);
    }
}
