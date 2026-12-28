package com.searcher.network;

import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.nio.file.Path;
import java.util.List;

import org.junit.jupiter.api.Disabled;
import org.junit.jupiter.api.Test;

import com.searcher.model.SearchMode;
import com.searcher.model.SearchResult;
import com.searcher.model.ServerResponse;

// Test connection between Java TcpClient and C++ TcpServer
// Important! Run the test manually in the editor by clicking the Run icon next to the test in your IDE.
// When backend server is not running, tests should throw EngineUnavailableException.
// Make sure to comment out Disabled line below before running the test. Uncomment it after running the test!
@Disabled("Manual integration test - start backend_cpp searcher_server on port 8080 first")
public class TcpClientLiveTest {

    @Test
    void communicatesWithRunningCppBackend() throws Exception {
        String folderToIndex = Path.of("src").toAbsolutePath().toString();

        try (TcpClient client = new TcpClient("127.0.0.1", 8080)) {
            // 1. Check status
            ServerResponse<Void> status = client.getStatus();
            // Correct console output contains: status=ok, engineState=READY
            System.out.println("STATUS: " + status);
            assertTrue(status.isOk());

            // 2. Index frontend_java/src
            ServerResponse<Void> indexed = client.indexPaths(List.of(folderToIndex));
            // Correct console output contains: status=ok, indexedFiles > 0 (number of .java
            // files)
            System.out.println("INDEX: " + indexed);
            assertTrue(indexed.isOk());
            assertTrue(indexed.getIndexedFiles() > 0);

            // 3. Hybrid search (BOTH)
            ServerResponse<List<SearchResult>> results = client.search("TcpClient", SearchMode.BOTH);
            // Correct console output contains: real SearchResult objects with non-empty
            // file, matchType (CONTENT or PATH), score, line and preview
            System.out.println("SEARCH: " + results);
            assertTrue(results.isOk());
            assertFalse(results.getResults().isEmpty());

            for (SearchResult r : results.getResults()) {
                System.out.println("  -> " + r);
            }
        }
    }
}
