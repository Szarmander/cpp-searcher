package com.searcher.ui;

import com.searcher.config.ConfigManager;
import com.searcher.network.TcpClient;
import javafx.application.Application;
import javafx.fxml.FXMLLoader;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.stage.Stage;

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

        FXMLLoader loader = new FXMLLoader(Objects.requireNonNull(getClass().getResource("/fxml/main-view.fxml")));
        Parent root = loader.load();

        this.controller = loader.getController();
        this.controller.initDependencies(configManager, tcpClient);

        Scene scene = new Scene(root, 760, 520);
        scene.getStylesheets().add(Objects.requireNonNull(getClass().getResource("/css/theme.css")).toExternalForm());

        primaryStage.setTitle("Searcher");
        primaryStage.setMinWidth(600);
        primaryStage.setMinHeight(380);
        primaryStage.setScene(scene);
        primaryStage.show();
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
