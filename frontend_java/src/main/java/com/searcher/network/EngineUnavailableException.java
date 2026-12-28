package com.searcher.network;

import java.io.IOException;

public class EngineUnavailableException extends IOException {

    public EngineUnavailableException(String message) {
        super(message);
    }

    public EngineUnavailableException(String message, Throwable cause) {
        super(message, cause);
    }
}
