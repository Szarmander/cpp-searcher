package com.searcher.ui;

import com.searcher.config.ConfigManager;
import com.searcher.model.ResultFilterManager;
import com.searcher.model.SearchMode;
import com.searcher.model.SearchResult;
import com.searcher.model.ServerResponse;
import com.searcher.network.EngineUnavailableException;
import com.searcher.network.TcpClient;
import com.searcher.renderer.ResultCard;
import com.searcher.renderer.ResultCardFactory;
import javafx.animation.PauseTransition;
import javafx.application.Platform;
import javafx.concurrent.Task;
import javafx.fxml.FXML;
import javafx.fxml.FXMLLoader;
import javafx.geometry.Rectangle2D;
import javafx.scene.Parent;
import javafx.scene.Scene;
import javafx.scene.control.*;
import javafx.scene.input.KeyCode;
import javafx.scene.layout.FlowPane;
import javafx.scene.layout.StackPane;
import javafx.scene.layout.VBox;
import javafx.scene.paint.Color;
import javafx.scene.shape.Circle;
import javafx.stage.*;
import javafx.util.Duration;

import java.io.IOException;
import java.util.ArrayList;
import java.util.List;
import java.util.Objects;
import java.util.concurrent.ExecutorService;
import java.util.concurrent.Executors;
import java.util.concurrent.atomic.AtomicLong;

public class MainController {
    @FXML
    private VBox rootWrapper;
    @FXML
    private Button minimizeButton;
    @FXML
    private Button closeButton;

    @FXML
    private StackPane searchIconHolder;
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
    private Button manageFoldersButton;
    @FXML
    private Button reindexButton;

    @FXML
    private FlowPane filterBar;
    @FXML
    private VBox resultsPanel;
    @FXML
    private ScrollPane resultsScrollPane;
    @FXML
    private VBox resultsContainer;
    @FXML
    private Label emptyStateLabel;
    @FXML
    private Label metaLabel;

    @FXML
    private Circle statusDot;
    @FXML
    private Label statusLabel;
    @FXML
    private Button reconnectButton;

    private static final double COLLAPSED_HEIGHT = 250;
    private static final double EXPANDED_HEIGHT = 600;

    private Stage stage;
    private ConfigManager configManager;
    private TcpClient tcpClient;

    private final ResultFilterManager filterManager = new ResultFilterManager();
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

    private String lastQuery = "";
    private SearchMode lastMode = SearchMode.BOTH;
    private long lastElapsedMs = 0;

    // initialize() runs after FXMLLoader injects the @FXML fields
    @FXML
    public void initialize() {
        minimizeButton.setGraphic(IconFactory.minimizeIcon());
        closeButton.setGraphic(IconFactory.closeIcon());
        searchIconHolder.getChildren().add(IconFactory.searchIcon(1.1));
        clearButton.setGraphic(IconFactory.closeIcon());
        manageFoldersButton.setGraphic(IconFactory.folderIcon());
        reindexButton.setGraphic(IconFactory.refreshIcon());
        reconnectButton.setGraphic(IconFactory.refreshIcon());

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
                filterManager.setResults(List.of());
                filterManager.clearFilters();
                setVisibleManaged(filterBar, false);
                setResultsPanelVisible(false);
                resultsContainer.getChildren().clear();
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
    public void initDependencies(Stage stage, ConfigManager configManager, TcpClient tcpClient) {
        this.stage = stage;
        this.configManager = configManager;
        this.tcpClient = tcpClient;

        WindowDragHelper.makeDraggable(rootWrapper, stage);
        selectModeToggle(configManager.getDefaultMode());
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

            lastQuery = query;
            lastMode = mode;
            lastElapsedMs = (System.nanoTime() - startNs) / 1_000_000;

            updateEngineState(response.getEngineState(), null, null);
            filterManager.clearFilters();
            filterManager.setResults(response.getResults());
            refreshFilterChips();
            renderFilteredCards();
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

    public void startIndexing() {
        List<String> paths = configManager.getPaths();
        if (paths.isEmpty()) return;

        reindexButton.setDisable(true);
        setLoading(true);
        updateEngineState("INDEXING", null, "Indexing " + paths.size() + " folder(s)...");

        Task<ServerResponse<Void>> task = new Task<>() {
            @Override
            protected ServerResponse<Void> call() throws Exception {
                return tcpClient.indexPaths(paths);
            }
        };

        task.setOnSucceeded(e -> {
            reindexButton.setDisable(false);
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
            reindexButton.setDisable(false);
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

    private void updateEngineState(String engineState, Integer indexedFiles, String customMessage) {
        statusDot.getStyleClass().removeAll("status-ready", "status-indexing", "status-idle", "status-error");
        String state = (engineState == null) ? "IDLE" : engineState.toUpperCase();

        String currentDotStyleClass;
        switch (state) {
            case "READY" -> {
                currentDotStyleClass = "status-ready";
                if (customMessage != null) {
                    statusLabel.setText(customMessage);
                } else if (indexedFiles != null) {
                    statusLabel.setText("Ready • " + indexedFiles + " files indexed");
                } else {
                    statusLabel.setText("Ready");
                }
            }
            case "INDEXING" -> {
                currentDotStyleClass = "status-indexing";
                statusLabel.setText(customMessage != null ? customMessage : "Indexing...");
            }
            case "ERROR_STATE", "OFFLINE" -> {
                currentDotStyleClass = "status-error";
                statusLabel.setText(customMessage != null ? customMessage : "Engine unavailable");
            }
            default -> {
                currentDotStyleClass = "status-idle";
                statusLabel.setText(customMessage != null ? customMessage : "Idle");
            }
        }

        statusDot.getStyleClass().add(currentDotStyleClass);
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
    private void onReindex() {
        if (configManager.getPaths().isEmpty()) {
            openFolderManager();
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

    @FXML
    private void onMinimize() {
        if (stage != null) {
            stage.setIconified(true);
        }
    }

    @FXML
    private void onClose() {
        if (stage != null) {
            stage.close();
        }
    }

    @FXML
    private void onManageFolders() {
        openFolderManager();
    }

    public void openFolderManager() {
        try {
            FXMLLoader loader = new FXMLLoader(Objects.requireNonNull(getClass().getResource("/fxml/folders-view.fxml")));
            Parent root = loader.load();

            Stage folderStage = new Stage(StageStyle.TRANSPARENT);
            folderStage.initOwner(stage);
            folderStage.initModality(Modality.APPLICATION_MODAL);

            Scene scene = new Scene(root, 520, 400);
            scene.setFill(Color.TRANSPARENT);
            scene.getStylesheets().add(Objects.requireNonNull(getClass().getResource("/css/theme.css")).toExternalForm());

            FoldersController controller = loader.getController();
            controller.init(
                    folderStage,
                    configManager,
                    this::startIndexing
            );

            double folderWidth = 520;
            double folderHeight = 400;
            Rectangle2D screenBounds = Screen.getPrimary().getVisualBounds();

            double targetX = stage.getX() + stage.getWidth() - 24;
            double targetY = stage.getY() + 36;

            if (targetX + folderWidth > screenBounds.getMaxX()) {
                targetX = Math.max(screenBounds.getMinX(), stage.getX() - folderWidth + 24);
            }
            if (targetY + folderHeight > screenBounds.getMaxY()) {
                targetY = Math.max(screenBounds.getMinY(), screenBounds.getMaxY() - folderHeight);
            }

            folderStage.setX(targetX);
            folderStage.setY(targetY);
            folderStage.setScene(scene);
            folderStage.showAndWait();
        } catch (IOException e) {
            System.err.println("[MainController] Failed to open Folder Manager: " + e.getMessage());
        }
    }

    private void refreshFilterChips() {
        filterBar.getChildren().clear();
        List<String> extensions = filterManager.getAvailableExtensions();
        boolean showFilters = extensions.size() > 1;
        setVisibleManaged(filterBar, showFilters);
        if (!showFilters) return;

        for (String ext : extensions) {
            Button chip = new Button(ext);
            chip.getStyleClass().add("filter-chip");
            if (filterManager.getAllowedExtensions().contains(ext)) {
                chip.getStyleClass().add("filter-chip-active");
            }
            chip.setOnAction(e -> {
                filterManager.toggleExtensionFilter(ext);
                refreshFilterChips();
                renderFilteredCards();
            });
            filterBar.getChildren().add(chip);
        }

        if (filterManager.hasActiveFilters()) {
            Button clear = new Button("Clear filters");
            clear.getStyleClass().add("filter-clear-btn");
            clear.setOnAction(e -> {
                filterManager.clearFilters();
                refreshFilterChips();
                renderFilteredCards();
            });
            filterBar.getChildren().add(clear);
        }
    }

    private void renderFilteredCards() {
        setResultsPanelVisible(true);
        resultsContainer.getChildren().clear();
        List<SearchResult> filtered = filterManager.getFilteredResults();

        if (filtered.isEmpty()) {
            showEmptyState(filterManager.hasActiveFilters() ? "No results match active filters." : "No matches found.");
            metaLabel.setText("0 results · " + lastElapsedMs + " ms");
            return;
        }

        List<ResultCard> cards = new ArrayList<>();
        for (SearchResult item : filtered) {
            cards.add(ResultCardFactory.create(item, lastQuery, lastMode));
        }

        for (ResultCard card : cards) {
            resultsContainer.getChildren().add(card.asNode());
        }

        int total = filterManager.getAllResults().size();
        String countText = (filtered.size() == total) ? filtered.size() + " result(s)" : filtered.size() + " of " + total + " result(s)";
        metaLabel.setText(countText + " · " + lastElapsedMs + " ms");
    }

    private void setResultsPanelVisible(boolean visible) {
        setVisibleManaged(resultsPanel, visible);
        if (stage != null) {
            stage.setHeight(visible ? EXPANDED_HEIGHT : COLLAPSED_HEIGHT);
        }
    }
}
