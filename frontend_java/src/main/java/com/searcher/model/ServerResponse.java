package com.searcher.model;

public class ServerResponse<T> {
    private String status;
    private String engineState;
    private String message;
    private T results;
    private int indexedFiles;

    public ServerResponse() {
        this.status = "";
        this.engineState = "";
        this.message = "";
        this.results = null;
        this.indexedFiles = 0;
    }

    public ServerResponse(String status, String engineState, String message, T results, int indexedFiles) {
        this.status = status;
        this.engineState = engineState;
        this.message = message;
        this.results = results;
        this.indexedFiles = indexedFiles;
    }

    public String getStatus() {
        return this.status;
    }

    public String getEngineState() {
        return this.engineState;
    }

    public String getMessage() {
        return this.message;
    }

    public T getResults() {
        return this.results;
    }

    public int getIndexedFiles() {
        return this.indexedFiles;
    }

    public boolean isOk() {
        return "ok".equalsIgnoreCase(this.status);
    }

    @Override
    public String toString() {
        return "ServerResponse [status=" + this.getStatus() + ", engineState=" + this.getEngineState() + ", message="
                + this.getMessage()
                + ", results=" + this.getResults() + ", indexedFiles=" + this.getIndexedFiles() + "]";
    }

}
