package com.searcher.ui;

import javafx.application.Application;
import javafx.scene.Scene;
import javafx.scene.control.Label;
import javafx.scene.layout.StackPane;
import javafx.stage.Stage;

public class SearcherApp extends Application{
    
    @Override
    public void start(Stage primaryStage) {
        Label label = new Label("Welcome to Searcher (" + System.getProperty("os.name") + "). Both JavaFX and Gson work properly.");
        StackPane root = new StackPane(label);
        Scene scene = new Scene(root, 500, 300);

        primaryStage.setTitle("Searcher - Welcome");
        primaryStage.setScene(scene);
        primaryStage.show();
    }

    public static void main(String[] args) {
        launch(args);
    }
}
