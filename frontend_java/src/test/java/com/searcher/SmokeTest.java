package com.searcher;

import org.junit.jupiter.api.Test;

import com.google.gson.Gson;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.util.Map;

class SmokeTest {

    @Test
    void environmentWorks() {
        assertEquals(2, 1 + 1);
    }

    @Test
    void gsonSerializesMapToJson() {
        String json = new Gson().toJson(Map.of("status", "ok"));
        assertTrue(json.contains("\"status\":\"ok\""));
    }
}
