package com.searcher.ui;

import com.searcher.config.ConfigManager;
import com.searcher.config.DefaultFoldersProvider;
import com.searcher.network.TcpClient;
import javafx.application.Application;
import javafx.application.Platform;
import javafx.fxml.FXMLLoader;
import javafx.geometry.Rectangle2D;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.paint.Color;
import javafx.stage.Screen;
import javafx.stage.Stage;
import javafx.stage.StageStyle;

import java.io.IOException;
import java.util.Objects;

public class SearcherApp extends Application {
    private MainController controller;
    private TcpClient tcpClient;

    @Override
    public void start(Stage primaryStage) throws IOException {
        ConfigManager configManager = new ConfigManager();
        configManager.load();

        // 2s connect timeout, 120s read timeout
        tcpClient = new TcpClient(configManager.getHost(), configManager.getPort(), 2000, 120_000);

        primaryStage.initStyle(StageStyle.TRANSPARENT);
        primaryStage.setTitle("Searcher");

        if (!configManager.isOnboardingCompleted()) {
            showWelcomeWindow(primaryStage, configManager);
        } else {
            showMainWindow(primaryStage, configManager, false, false);
        }
    }

    private void showWelcomeWindow(Stage primaryStage, ConfigManager configManager) throws IOException {
        FXMLLoader loader = new FXMLLoader(Objects.requireNonNull(getClass().getResource("/fxml/welcome-view.fxml")));
        Parent root = loader.load();

        Scene scene = new Scene(root, 640, 500);
        scene.setFill(Color.TRANSPARENT);
        applyTheme(scene);

        WelcomeController welcomeController = loader.getController();
        welcomeController.init(primaryStage, isDefaultMode -> {
            if (isDefaultMode) {
                configManager.setPaths(DefaultFoldersProvider.getDefaultFolders());
            }
            configManager.setOnboardingCompleted(true);

            try {
                configManager.save();
            } catch (IOException e) {
                System.err.println("[SearcherApp] Failed to save config: " + e.getMessage());
            }

            try {
                showMainWindow(primaryStage, configManager, isDefaultMode, !isDefaultMode);
            } catch (IOException e) {
                System.err.println("[SearcherApp] Failed to open Main Window: " + e.getMessage());
            }
        });

        primaryStage.setScene(scene);
        primaryStage.centerOnScreen();
        primaryStage.show();
    }

    private void showMainWindow(Stage primaryStage, ConfigManager configManager, boolean autoIndex, boolean openFolderManagerImmediately) throws IOException {
        FXMLLoader loader = new FXMLLoader(Objects.requireNonNull(getClass().getResource("/fxml/main-view.fxml")));
        Parent root = loader.load();

        this.controller = loader.getController();
        this.controller.initDependencies(primaryStage, configManager, tcpClient);

        Scene scene = new Scene(root, 820, 250);
        scene.setFill(Color.TRANSPARENT);
        applyTheme(scene);

        primaryStage.setScene(scene);
        Rectangle2D bounds = Screen.getPrimary().getVisualBounds();
        primaryStage.setX(bounds.getMinX() + (bounds.getWidth() - 820) / 2.0);
        primaryStage.setY(bounds.getMinY() + bounds.getHeight() * 0.14);
        primaryStage.show();

        if (autoIndex) {
            Platform.runLater(() -> controller.startIndexing());
        } else if (openFolderManagerImmediately) {
            Platform.runLater(() -> controller.openFolderManager());
        }
    }

    private void applyTheme(Scene scene) {
        scene.getStylesheets().add(Objects.requireNonNull(getClass().getResource("/css/theme.css")).toExternalForm());
    }

    @Override
    public void stop() {
        if (controller != null) {
            controller.shutdown();
        }

        if (tcpClient != null) {
            tcpClient.close();
        }
    }

    public static void main(String[] args) {
        launch(args);
    }
}
