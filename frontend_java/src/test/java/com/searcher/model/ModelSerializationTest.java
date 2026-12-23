package com.searcher.model;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.lang.reflect.Type;
import java.util.List;

import org.junit.jupiter.api.Disabled;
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
    @Disabled("TBD") // Remove after implementing
    void serializesSearchRequestStatus() {
        // TBD
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void serializesSearchRequestIndex() {
        // TBD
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
    @Disabled("TBD") // Remove after implementing
    void deserializesErrorServerResponse() {
        // TBD
    }

    @Test
    void setsSearchModeFromStringPath() {
        // Act: Create a SearchMode from " pAtH  " string
        SearchMode searchMode = SearchMode.fromString(" pAtH  ");

        // Assert
        assertEquals(SearchMode.PATH, searchMode);
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void setsSearchModeFromStringContent() {
        // TBD
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void setsSearchModeFromStringRegex() {
        // TBD
    }

    @Test
    @Disabled("TBD") // Remove after implementing
    void setsSearchModeFromStringInvalidInput() {
        // TBD
    }
}
