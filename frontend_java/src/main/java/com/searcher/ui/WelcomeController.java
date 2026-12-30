package com.searcher.ui;

import com.searcher.config.DefaultFoldersProvider;
import javafx.fxml.FXML;
import javafx.scene.control.Button;
import javafx.scene.control.Label;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.stage.Stage;

import java.util.List;
import java.util.function.Consumer;

public class WelcomeController {
    @FXML
    private StackPane rootWrapper;
    @FXML
    private Button closeButton;
    @FXML
    private StackPane heroIconHolder;
    @FXML
    private StackPane defaultIconHolder;
    @FXML
    private StackPane advancedIconHolder;
    @FXML
    private VBox defaultModeCard;
    @FXML
    private VBox advancedModeCard;
    @FXML
    private VBox defaultFoldersList;

    private boolean defaultModeSelected = true;
    private Stage stage;
    private Consumer<Boolean> onContinueCallback;

    @FXML
    public void initialize() {
        closeButton.setGraphic(IconFactory.closeIcon());
        heroIconHolder.getChildren().add(IconFactory.searchIcon(2.0));
        defaultIconHolder.getChildren().add(IconFactory.folderIcon());
        advancedIconHolder.getChildren().add(IconFactory.wrenchIcon(1.1));

        // Populate folder bullet list dynamically for user OS
        List<String> folderNames = DefaultFoldersProvider.getFolderNamesForOs(System.getProperty("os.name", ""));
        for (String name : folderNames) {
            Label bullet = new Label("•  " + name);
            bullet.getStyleClass().add("mode-card-bullet");
            defaultFoldersList.getChildren().add(bullet);
        }

        updateCardSelectionStyles();
    }

    private void updateCardSelectionStyles() {
        defaultModeCard.getStyleClass().remove("mode-card-selected");
        advancedModeCard.getStyleClass().remove("mode-card-selected");

        if (defaultModeSelected) {
            defaultModeCard.getStyleClass().add("mode-card-selected");
        } else {
            advancedModeCard.getStyleClass().add("mode-card-selected");
        }
    }

    public void init(Stage stage, Consumer<Boolean> onContinueCallback) {
        this.stage = stage;
        this.onContinueCallback = onContinueCallback;
        WindowDragHelper.makeDraggable(rootWrapper, stage);
    }

    @FXML
    private void onSelectDefaultMode() {
        defaultModeSelected = true;
        updateCardSelectionStyles();
    }

    @FXML
    private void onSelectAdvancedMode() {
        defaultModeSelected = false;
        updateCardSelectionStyles();
    }

    @FXML
    private void onContinue() {
        if (onContinueCallback != null) {
            onContinueCallback.accept(defaultModeSelected);
        }
    }

    @FXML
    private void onClose() {
        if (stage != null) {
            stage.close();
        }
    }
}
