package com.searcher;

import com.google.gson.Gson;
import com.searcher.ui.SearcherApp;

import javafx.application.Application;

import java.util.Map;

public class Main {
    public static void main(String[] args) {
        String json = new Gson().toJson(Map.of(
                "app", "Searcher Frontend (JavaFX)",
                "os", System.getProperty("os.name"),
                "status", "ok"
        ));
        System.out.println(json);

        Application.launch(SearcherApp.class, args);
    }
}
