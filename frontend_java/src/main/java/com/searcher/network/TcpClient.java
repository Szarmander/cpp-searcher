package com.searcher.network;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.lang.reflect.Type;
import java.net.ConnectException;
import java.net.InetSocketAddress;
import java.net.Socket;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.Objects;

import com.google.gson.Gson;
import com.google.gson.JsonSyntaxException;
import com.google.gson.reflect.TypeToken;
import com.searcher.config.ConfigManager;
import com.searcher.model.SearchMode;
import com.searcher.model.SearchRequest;
import com.searcher.model.SearchResult;
import com.searcher.model.ServerResponse;

public class TcpClient implements AutoCloseable {
    private static final int DEFAULT_CONNECT_TIMEOUT_MS = 2000;
    private static final int DEFAULT_READ_TIMEOUT_MS = 10000;

    private final String host;
    private final int port;
    private final int connectTimeoutMs;
    private final int readTimeoutMs;
    private final Gson gson;
    private final Thread shutdownHook;
    private Socket socket;
    private BufferedReader reader;
    private BufferedWriter writer;

    public TcpClient(ConfigManager config) {
        this(config.getHost(), config.getPort());
    }

    public TcpClient(String host, int port) {
        this(host, port, DEFAULT_CONNECT_TIMEOUT_MS, DEFAULT_READ_TIMEOUT_MS);
    }

    public TcpClient(String host, int port, int connectTimeoutMs, int readTimeoutMs) {
        if (host == null || host.isBlank()) {
            throw new IllegalArgumentException("Host must not be null or blank");
        }

        if (port < 1 || port > 65535) {
            throw new IllegalArgumentException("Port must be in range [1, 65535]");
        }

        if (connectTimeoutMs <= 0 || readTimeoutMs <= 0) {
            throw new IllegalArgumentException("Timeouts must be positive");
        }

        this.host = host.trim();
        this.port = port;
        this.connectTimeoutMs = connectTimeoutMs;
        this.readTimeoutMs = readTimeoutMs;
        this.gson = new Gson();

        // We create a separate Thread for closing the connection called tcp-client-shutdown-hook
        this.shutdownHook = new Thread(this::close, "tcp-client-shutdown-hook");
        try {
            Runtime.getRuntime().addShutdownHook(this.shutdownHook);
        } catch (IllegalStateException ignored) {
            // JVM is already shutting down
        }
    }

    public synchronized boolean isConnected() {
        return socket != null && socket.isConnected() && !socket.isClosed();
    }

    private void ensureConnected() throws IOException {
        if (isConnected()) return;
        closeSocketOnly();

        Socket newSocket = new Socket();
        newSocket.connect(new InetSocketAddress(host, port), connectTimeoutMs);
        newSocket.setSoTimeout(readTimeoutMs);

        this.socket = newSocket;
        this.reader = new BufferedReader(new InputStreamReader(newSocket.getInputStream(), StandardCharsets.UTF_8));
        this.writer = new BufferedWriter(new OutputStreamWriter(newSocket.getOutputStream(), StandardCharsets.UTF_8));
    }

    private void closeSocketOnly() {
        if (writer != null) {
            try {
                writer.close();
            } catch (IOException ignored) {
            }

            writer = null;
        }

        if (reader != null) {
            try {
                reader.close();
            } catch (IOException ignored) {
            }

            reader = null;
        }

        if (socket != null) {
            try {
                socket.close();
            } catch (IOException ignored) {
            }

            socket = null;
        }
    }

    @Override
    public synchronized void close() {
        closeSocketOnly();

        if (Thread.currentThread() != shutdownHook) {
            try {
                Runtime.getRuntime().removeShutdownHook(shutdownHook);
            } catch (IllegalStateException ignored) {
                // JVM is already shutting down
            }
        }
    }

    // Sending JSON API requests
    public synchronized <T> ServerResponse<T> sendRequest(SearchRequest request, Type responseType) throws EngineUnavailableException {
        Objects.requireNonNull(request, "Request must not be null");
        Objects.requireNonNull(responseType, "Response type must not be null");

        try {
            ensureConnected();

            String json = gson.toJson(request);
            writer.write(json);
            writer.write('\n');
            writer.flush();

            String responseLine = reader.readLine();
            if (responseLine == null) {
                closeSocketOnly();
                throw new EngineUnavailableException("Search engine closed the connection unexpectedly");
            }

            ServerResponse<T> response = gson.fromJson(responseLine, responseType);
            if (response == null) {
                throw new EngineUnavailableException("Received empty response from search engine");
            }

            return response;
        } catch (ConnectException e) {
            closeSocketOnly();
            throw new EngineUnavailableException("Cannot connect to search engine at " + host + ":" + port, e);
        } catch (SocketTimeoutException e) {
            closeSocketOnly();
            throw new EngineUnavailableException("Search engine timed out at " + host + ":" + port, e);
        } catch (JsonSyntaxException e) {
            throw new EngineUnavailableException("Invalid JSON received from search engine", e);
        } catch (IOException e) {
            closeSocketOnly();
            throw new EngineUnavailableException("Communication error with search engine: " + e.getMessage(), e);
        }
    }

    public ServerResponse<List<SearchResult>> search(String query, SearchMode mode) throws EngineUnavailableException {
        // Get underlying data type from search result
        Type type = new TypeToken<ServerResponse<List<SearchResult>>>() {}.getType();

        return sendRequest(SearchRequest.search(query, mode), type);
    }

    public ServerResponse<Void> getStatus() throws EngineUnavailableException {
        Type type = new TypeToken<ServerResponse<Void>>() {}.getType();
        
        return sendRequest(SearchRequest.status(), type);
    }

    public ServerResponse<Void> indexPaths(List<String> paths) throws EngineUnavailableException {
        Type type = new TypeToken<ServerResponse<Void>>() {}.getType();

        return sendRequest(SearchRequest.index(paths), type);
    }
}
