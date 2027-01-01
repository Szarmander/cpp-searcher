package com.searcher.model;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.lang.reflect.Type;
import java.util.List;

import org.junit.jupiter.api.Test;

import com.google.gson.Gson;
import com.google.gson.reflect.TypeToken;

public class ModelSerializationTest {

    private final Gson gson = new Gson();

    @Test
    void serializesSearchRequestSearch() {
        // Arrange: running a SearchRequest with mode search
        SearchRequest searchRequest = SearchRequest.search("raport c++", SearchMode.BOTH);
        
        // Act: serializing SearchRequest object with Gson to JSON
        String json = gson.toJson(searchRequest);

        // Assert
        assertTrue(json.contains("\"action\":\"search\""));
        assertTrue(json.contains("\"query\":\"raport c++\""));
        assertTrue(json.contains("\"mode\":\"BOTH\""));
        assertFalse(json.contains("\"paths\""));
    }

    @Test
    void serializesSearchRequestStatus() {
        SearchRequest searchRequest = SearchRequest.status();

        String json = gson.toJson(searchRequest);

        assertTrue(json.contains("\"action\":\"status\""));
        assertFalse(json.contains("\"query\""));
        assertFalse(json.contains("\"mode\""));
        assertFalse(json.contains("\"paths\""));
    }

    @Test
    void serializesSearchRequestIndex() {
        SearchRequest searchRequest = SearchRequest.index(List.of("C:/docs", "/Users/jan/notes"));

        String json = gson.toJson(searchRequest);

        assertTrue(json.contains("\"action\":\"index\""));
        assertTrue(json.contains("\"paths\":[\"C:/docs\",\"/Users/jan/notes\"]"));
        assertFalse(json.contains("\"query\""));
        assertFalse(json.contains("\"mode\""));
    }

    @Test
    void deserializesServerResponseWithSearchResults() {
        // Arrange: Example JSON server response
        String json = """
                {
                  "status": "ok",
                  "engineState": "READY",
                  "results": [
                    {
                      "file": "/Users/jan/docs/raport_projekt.txt",
                      "matchType": "CONTENT",
                      "score": 5,
                      "line": 12,
                      "preview": "...opisuje raport z projektu w C++..."
                    }
                  ]
                }
                """;
        
        // Act: deserializing the JSON output to ServerResponse object with Gson
        Type responseType = new TypeToken<ServerResponse<List<SearchResult>>>(){}.getType();
        ServerResponse<List<SearchResult>> response = gson.fromJson(json, responseType);

        // Assert
        assertNotNull(response);
        assertTrue(response.isOk());
        assertEquals("READY", response.getEngineState());
        assertEquals(1, response.getResults().size());

        SearchResult first = response.getResults().get(0);
        assertEquals("/Users/jan/docs/raport_projekt.txt", first.getFile());
        assertEquals("CONTENT", first.getMatchType());
        assertEquals(5, first.getScore());
        assertEquals(12, first.getLine());
        assertEquals("...opisuje raport z projektu w C++...", first.getPreview());
    }

    @Test
    void deserializesErrorServerResponse() {
        String json = """
                {
                  "status": "error",
                  "message": "Missing 'paths' or 'path' field"
                }
                """;

        Type responseType = new TypeToken<ServerResponse<List<SearchResult>>>(){}.getType();
        ServerResponse<List<SearchResult>> response = gson.fromJson(json, responseType);

        assertNotNull(response);
        assertFalse(response.isOk());
        assertEquals("error", response.getStatus());
        assertEquals("Missing 'paths' or 'path' field", response.getMessage());
        assertNull(response.getResults());
    }

    @Test
    void setsSearchModeFromStringPath() {
        // Act: Create a SearchMode from " pAtH  " string
        SearchMode searchMode = SearchMode.fromString(" pAtH  ");

        // Assert
        assertEquals(SearchMode.PATH, searchMode);
    }

    @Test
    void setsSearchModeFromStringContent() {
        SearchMode searchMode = SearchMode.fromString(" cOnTeNt ");

        assertEquals(SearchMode.CONTENT, searchMode);
    }

    @Test
    void setsSearchModeFromStringRegex() {
        SearchMode searchMode = SearchMode.fromString("  ReGeX ");

        assertEquals(SearchMode.REGEX, searchMode);
    }

    @Test
    void setsSearchModeFromStringInvalidInput() {
        assertEquals(SearchMode.BOTH, SearchMode.fromString("abc"));
        assertEquals(SearchMode.BOTH, SearchMode.fromString(""));
        assertEquals(SearchMode.BOTH, SearchMode.fromString(null));
    }
}
