package com.searcher.ui;

import com.searcher.config.ConfigManager;
import com.searcher.model.SearchMode;
import com.searcher.model.SearchResult;
import com.searcher.model.ServerResponse;
import com.searcher.network.EngineUnavailableException;
import com.searcher.network.TcpClient;
import javafx.animation.PauseTransition;
import javafx.application.Platform;
import javafx.concurrent.Task;
import javafx.fxml.FXML;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.FlowPane;
import javafx.scene.layout.HBox;
import javafx.scene.layout.VBox;
import javafx.scene.shape.Circle;
import javafx.stage.DirectoryChooser;
import javafx.util.Duration;

import java.io.File;
import java.io.IOException;
import java.nio.file.Path;
import java.util.List;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicLong;

public class MainController {
    @FXML
    private TextField searchField;
    @FXML
    private ProgressIndicator loadingSpinner;
    @FXML
    private Button clearButton;

    @FXML
    private ToggleGroup modeToggleGroup;
    @FXML
    private ToggleButton bothToggle;
    @FXML
    private ToggleButton pathToggle;
    @FXML
    private ToggleButton contentToggle;
    @FXML
    private ToggleButton regexToggle;

    @FXML
    private Button addFolderButton;
    @FXML
    private Button reindexButton;
    @FXML
    private FlowPane foldersPane;

    @FXML
    private ScrollPane resultsScrollPane;
    @FXML
    private VBox resultsContainer;
    @FXML
    private Label emptyStateLabel;

    @FXML
    private Circle statusDot;
    @FXML
    private Label statusLabel;
    @FXML
    private Label metaLabel;
    @FXML
    private Button reconnectButton;

    private ConfigManager configManager;
    private TcpClient tcpClient;

    // Single-thread daemon executor for Tcp connection
    private final ExecutorService executor = Executors.newSingleThreadExecutor(r -> {
        Thread t = new Thread(r, "searcher-worker");
        t.setDaemon(true);
        return t;
    });
    private final PauseTransition debounceTimer = new PauseTransition(Duration.millis(300));
    private Task<ServerResponse<List<SearchResult>>> currentSearchTask;
    // searchSeq guarantees stale responses never overwrite newer ones
    private final AtomicLong searchSeq = new AtomicLong(0);

    // initialize() runs after FXMLLoader injects the @FXML fields
    @FXML
    public void initialize() {
        bothToggle.setUserData(SearchMode.BOTH);
        pathToggle.setUserData(SearchMode.PATH);
        contentToggle.setUserData(SearchMode.CONTENT);
        regexToggle.setUserData(SearchMode.REGEX);

        // Live search with 300ms PauseTransition debouncing
        searchField.textProperty().addListener((obs, oldText, newText) -> {
            boolean hasText = newText != null && !newText.isBlank();
            setVisibleManaged(clearButton, hasText);
            debounceTimer.stop();

            if (!hasText) {
                cancelCurrentSearch();
                showEmptyState("Type to search indexed files...");
                metaLabel.setText("");
                return;
            }

            debounceTimer.setOnFinished(e -> startSearch(newText.trim()));
            debounceTimer.playFromStart();
        });

        // Enter = search immediately; Esc = clear search bar
        searchField.setOnKeyPressed(e -> {
            if (e.getCode() == KeyCode.ENTER) {
                debounceTimer.stop();
                String query = searchField.getText();
                if (query != null && !query.isBlank()) startSearch(query.trim());
            } else if (e.getCode() == KeyCode.ESCAPE) onClearSearch();
        });

        // Segmented SearchMode switcher
        modeToggleGroup.selectedToggleProperty().addListener((obs, oldToggle, newToggle) -> {
            if (newToggle == null) {
                modeToggleGroup.selectToggle(oldToggle);
                return;
            }

            SearchMode selected = getSelectedMode();
            if (configManager != null) {
                configManager.setDefaultMode(selected);
                saveConfigQuietly();
            }

            String query = searchField.getText();
            if (query != null && !query.isBlank()) {
                debounceTimer.stop();
                startSearch(query.trim());
            }
        });
    }

    // initDependencies is called by SearcherApp after loading
    public void initDependencies(ConfigManager configManager, TcpClient tcpClient) {
        this.configManager = configManager;
        this.tcpClient = tcpClient;

        selectModeToggle(configManager.getDefaultMode());
        refreshFolderChips();
        checkEngineStatus();
        Platform.runLater(() -> searchField.requestFocus());
    }

    private void setVisibleManaged(javafx.scene.Node node, boolean visible) {
        node.setVisible(visible);
        node.setManaged(visible);
    }

    private void cancelCurrentSearch() {
        if (currentSearchTask != null && currentSearchTask.isRunning()) currentSearchTask.cancel(false);
    }

    private void showEmptyState(String message) {
        resultsContainer.getChildren().clear();
        emptyStateLabel.setText(message);
        resultsContainer.getChildren().add(emptyStateLabel);
    }

    private void startSearch(String query) {
        cancelCurrentSearch();
        long requestId = searchSeq.incrementAndGet();
        SearchMode mode = getSelectedMode();
        long startNs = System.nanoTime();
        setLoading(true);

        Task<ServerResponse<List<SearchResult>>> task = new Task<>() {
            @Override
            protected ServerResponse<List<SearchResult>> call() throws Exception {
                if (isCancelled() || requestId != searchSeq.get()) return null;
                return tcpClient.search(query, mode);
            }
        };

        task.setOnSucceeded(e -> {
            if (requestId != searchSeq.get()) return;
            setLoading(false);

            ServerResponse<List<SearchResult>> response = task.getValue();
            if (response == null) return;
            if (!response.isOk()) {
                updateEngineState("ERROR_STATE", null, "Error: " + response.getMessage());
                return;
            }

            long elapsedMs = (System.nanoTime() - startNs) / 1_000_000;
            updateEngineState(response.getEngineState(), null, null);
            renderResults(response.getResults(), elapsedMs);
        });

        task.setOnFailed(e -> {
            if (requestId != searchSeq.get()) return;
            setLoading(false);
            handleNetworkError(task.getException());
        });

        currentSearchTask = task;
        executor.submit(task);
    }

    private void checkEngineStatus() {
        setLoading(true);
        Task<ServerResponse<Void>> task = new Task<>() {
            @Override
            protected ServerResponse<Void> call() throws Exception {
                return tcpClient.getStatus();
            }
        };

        task.setOnSucceeded(e -> {
            setLoading(false);
            ServerResponse<Void> resp = task.getValue();
            if (resp != null && resp.isOk()) {
                updateEngineState(resp.getEngineState(), resp.getIndexedFiles(), null);
            } else {
                updateEngineState("ERROR_STATE", null, "Engine returned an error");
            }
        });

        task.setOnFailed(e -> {
            setLoading(false);
            handleNetworkError(task.getException());
        });

        executor.submit(task);
    }

    private void startIndexing() {
        List<String> paths = configManager.getPaths();
        if (paths.isEmpty()) return;

        setIndexingControlsDisabled(true);
        setLoading(true);
        updateEngineState("INDEXING", null, "Indexing " + paths.size() + " folder(s)...");

        Task<ServerResponse<Void>> task = new Task<>() {
            @Override
            protected ServerResponse<Void> call() throws Exception {
                return tcpClient.indexPaths(paths);
            }
        };

        task.setOnSucceeded(e -> {
            setIndexingControlsDisabled(false);
            setLoading(false);
            ServerResponse<Void> resp = task.getValue();

            if (resp != null && resp.isOk()) {
                updateEngineState(resp.getEngineState(), resp.getIndexedFiles(), null);
                String query = searchField.getText();
                if (query != null && !query.isBlank()) {
                    startSearch(query.trim());
                }
            } else {
                updateEngineState("ERROR_STATE", null, "Indexing failed: " + (resp != null ? resp.getMessage() : "unknown error"));
            }
        });

        task.setOnFailed(e -> {
            setIndexingControlsDisabled(false);
            setLoading(false);
            handleNetworkError(task.getException());
        });

        executor.submit(task);
    }

    private SearchMode getSelectedMode() {
        Toggle selected = modeToggleGroup.getSelectedToggle();
        if (selected != null && selected.getUserData() instanceof SearchMode mode) return mode;

        return SearchMode.BOTH;
    }

    private void selectModeToggle(SearchMode mode) {
        if (mode == null) {
            modeToggleGroup.selectToggle(bothToggle);
            return;
        }

        switch (mode) {
            case PATH -> modeToggleGroup.selectToggle(pathToggle);
            case CONTENT -> modeToggleGroup.selectToggle(contentToggle);
            case REGEX -> modeToggleGroup.selectToggle(regexToggle);
            case BOTH -> modeToggleGroup.selectToggle(bothToggle);
        }
    }

    private void setLoading(boolean loading) {
        setVisibleManaged(loadingSpinner, loading);
    }

    private void setIndexingControlsDisabled(boolean disabled) {
        addFolderButton.setDisable(disabled);
        reindexButton.setDisable(disabled);
    }

    private void updateEngineState(String engineState, Integer indexedFiles, String customMessage) {
        statusDot.getStyleClass().removeAll("status-ready", "status-indexing", "status-idle", "status-error");
        String state = (engineState == null) ? "IDLE" : engineState.toUpperCase();

        switch (state) {
            case "READY" -> {
                statusDot.getStyleClass().add("status-ready");
                if (customMessage != null) {
                    statusLabel.setText(customMessage);
                } else if (indexedFiles != null) {
                    statusLabel.setText("Ready • " + indexedFiles + " files indexed");
                } else {
                    statusLabel.setText("Ready");
                }
            }
            case "INDEXING" -> {
                statusDot.getStyleClass().add("status-indexing");
                statusLabel.setText(customMessage != null ? customMessage : "Indexing...");
            }
            case "ERROR_STATE", "OFFLINE" -> {
                statusDot.getStyleClass().add("status-error");
                statusLabel.setText(customMessage != null ? customMessage : "Engine unavailable");
            }
            default -> {
                statusDot.getStyleClass().add("status-idle");
                statusLabel.setText(customMessage != null ? customMessage : "Idle");
            }
        }
    }

    private void refreshFolderChips() {
        foldersPane.getChildren().clear();
        List<String> paths = configManager.getPaths();
        setVisibleManaged(foldersPane, !paths.isEmpty());

        for (String path : paths) {
            Path p = Path.of(path);
            String shortName = (p.getFileName() != null) ? p.getFileName().toString() : path;

            Label nameLabel = new Label(shortName);
            Tooltip.install(nameLabel, new Tooltip(path));

            Button removeBtn = new Button("✕");
            removeBtn.getStyleClass().add("chip-remove");
            removeBtn.setOnAction(e -> {
                configManager.removePath(path);
                saveConfigQuietly();
                refreshFolderChips();
            });

            HBox chip = new HBox(nameLabel, removeBtn);
            chip.getStyleClass().add("folder-chip");
            foldersPane.getChildren().add(chip);
        }
    }

    // Temporary rows, will be replaced by polymorphic cards
    private void renderResults(List<SearchResult> results, long elapsedMs) {
        resultsContainer.getChildren().clear();

        if (results == null || results.isEmpty()) {
            showEmptyState("No matches found.");
            metaLabel.setText("0 results • " + elapsedMs + " ms");
            return;
        }

        metaLabel.setText(results.size() + " result(s) • " + elapsedMs + " ms");

        for (SearchResult item : results) {
            Path p = Path.of(item.getFile());
            String fileName = (p.getFileName() != null) ? p.getFileName().toString() : item.getFile();

            Label title = new Label(fileName + "  [" + item.getMatchType() + "]");
            title.getStyleClass().add("result-title");

            Label pathLabel = new Label(item.getFile());
            pathLabel.getStyleClass().add("result-subtitle");

            VBox row = new VBox(title, pathLabel);
            if (item.getPreview() != null && !item.getPreview().isBlank()) {
                Label preview = new Label("Line " + item.getLine() + ": " + item.getPreview());
                preview.getStyleClass().add("result-subtitle");
                row.getChildren().add(preview);
            }

            row.getStyleClass().add("result-row");
            resultsContainer.getChildren().add(row);
        }
    }

    private void handleNetworkError(Throwable error) {
        if (error instanceof EngineUnavailableException) {
            updateEngineState("OFFLINE", null, "Engine offline (" + configManager.getHost() + ":" + configManager.getPort() + ")");
        } else {
            updateEngineState("ERROR_STATE", null, "Error: " + (error != null ? error.getMessage() : "unknown"));
        }
    }

    @FXML
    private void onClearSearch() {
        searchField.clear();
        searchField.requestFocus();
    }

    @FXML
    private void onAddFolder() {
        DirectoryChooser chooser = new DirectoryChooser();
        chooser.setTitle("Select folder to index");
        File selected = chooser.showDialog(searchField.getScene().getWindow());

        if (selected != null) {
            configManager.addPath(selected.getAbsolutePath());
            saveConfigQuietly();
            refreshFolderChips();
            startIndexing();
        }
    }

    @FXML
    private void onReindex() {
        if (configManager.getPaths().isEmpty()) {
            onAddFolder();
            return;
        }
        startIndexing();
    }

    @FXML
    private void onReconnect() {
        checkEngineStatus();
    }

    private void saveConfigQuietly() {
        try {
            configManager.save();
        } catch (IOException e) {
            System.err.println("[ConfigManager] Failed to save config: " + e.getMessage());
        }
    }

    public void shutdown() {
        debounceTimer.stop();
        cancelCurrentSearch();
        executor.shutdownNow();

        if (tcpClient != null) tcpClient.close();
        if (configManager != null) saveConfigQuietly();
    }
}
