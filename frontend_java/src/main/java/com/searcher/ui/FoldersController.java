package com.searcher.ui;

import com.searcher.config.ConfigManager;
import javafx.fxml.FXML;
import javafx.geometry.Pos;
import javafx.scene.control.Button;
import javafx.scene.control.Label;
import javafx.scene.control.Tooltip;
import javafx.scene.layout.*;
import javafx.scene.shape.SVGPath;
import javafx.stage.DirectoryChooser;
import javafx.stage.Stage;

import java.io.File;
import java.io.IOException;
import java.util.List;

public class FoldersController {
    @FXML
    private VBox rootWrapper;
    @FXML
    private StackPane headerIconHolder;
    @FXML
    private Button closeButton;
    @FXML
    private Button addFolderButton;
    @FXML
    private VBox foldersListContainer;

    private Stage stage;
    private ConfigManager configManager;
    private Runnable onReindexRequested;

    @FXML
    public void initialize() {
        SVGPath folderIcon = IconFactory.folderIcon();
        folderIcon.setScaleX(1.3);
        folderIcon.setScaleY(1.3);
        headerIconHolder.getChildren().add(folderIcon);

        closeButton.setGraphic(IconFactory.closeIcon());
    }

    public void init(
            Stage stage,
            ConfigManager configManager,
            Runnable onReindexRequested) {
        this.stage = stage;
        this.configManager = configManager;
        this.onReindexRequested = onReindexRequested;

        WindowDragHelper.makeDraggable(rootWrapper, stage);
        refreshFolderRows();
    }

    private void refreshFolderRows() {
        foldersListContainer.getChildren().clear();
        List<String> paths = configManager.getPaths();

        if (paths.isEmpty()) {
            Label empty = new Label("No folders selected yet. Click \"+ Add folder\" to add one.");
            empty.getStyleClass().add("empty-state");
            foldersListContainer.getChildren().add(empty);
            return;
        }

        for (String folderPath : paths) {
            Label pathLabel = new Label(shortenPath(folderPath));
            pathLabel.getStyleClass().add("folder-row-path");
            Tooltip.install(pathLabel, new Tooltip(folderPath));

            Region spacer = new Region();
            HBox.setHgrow(spacer, Priority.ALWAYS);

            Button removeBtn = new Button();
            removeBtn.setGraphic(IconFactory.minimizeIcon());
            removeBtn.getStyleClass().add("folder-remove-btn");
            Tooltip.install(removeBtn, new Tooltip("Remove folder"));
            removeBtn.setOnAction(e -> {
                configManager.removePath(folderPath);
                saveConfigQuietly();
                refreshFolderRows();
                triggerReindex();
            });

            HBox row = new HBox(10, pathLabel, spacer, removeBtn);
            row.setAlignment(Pos.CENTER_LEFT);
            row.getStyleClass().add("folder-row");
            foldersListContainer.getChildren().add(row);
        }
    }

    private void saveConfigQuietly() {
        try {
            configManager.save();
        } catch (IOException e) {
            System.err.println("[FoldersController] Failed to save config: " + e.getMessage());
        }
    }

    private void triggerReindex() {
        if (onReindexRequested != null) {
            onReindexRequested.run();
        }
    }

    private static String shortenPath(String fullPath) {
        if (fullPath == null || fullPath.length() <= 48) {
            return (fullPath == null) ? "" : fullPath;
        }

        String normalized = fullPath.replace('\\', '/');
        int firstSlash = normalized.indexOf('/');
        int lastSlash = normalized.lastIndexOf('/');
        if (firstSlash > 0 && lastSlash > firstSlash) {
            return normalized.substring(0, firstSlash + 1) + ".../" + normalized.substring(lastSlash + 1);
        }

        return "..." + normalized.substring(normalized.length() - 45);
    }

    @FXML
    private void onAddFolder() {
        DirectoryChooser chooser = new DirectoryChooser();
        chooser.setTitle("Select folder to index");
        File selected = chooser.showDialog(stage);

        if (selected != null) {
            configManager.addPath(selected.getAbsolutePath());
            saveConfigQuietly();
            refreshFolderRows();
            triggerReindex();
        }
    }

    @FXML
    private void onClose() {
        if (stage != null) {
            stage.close();
        }
    }
}
