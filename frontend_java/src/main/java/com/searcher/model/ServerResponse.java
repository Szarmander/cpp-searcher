package com.searcher.model;

public class ServerResponse<T> {
    private String status;
    private String engineState;
    private String message;
    private T results;

    public ServerResponse() {
        this.status = "";
        this.engineState = "";
        this.message = "";
        this.results = null;
    }

    public ServerResponse(String status, String engineState, String message, T results) {
        this.status = status;
        this.engineState = engineState;
        this.message = message;
        this.results = results;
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

    public boolean isOk() {
        return "ok".equalsIgnoreCase(this.status);
    }

    @Override
    public String toString() {
        return "ServerResponse [status=" + this.getStatus() + ", engineState=" + this.getEngineState() + ", message=" + this.getMessage()
                + ", results=" + this.getResults() + "]";
    }

}
