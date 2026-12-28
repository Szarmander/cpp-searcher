package com.searcher.network;

import static org.junit.jupiter.api.Assertions.assertEquals;
import static org.junit.jupiter.api.Assertions.assertFalse;
import static org.junit.jupiter.api.Assertions.assertInstanceOf;
import static org.junit.jupiter.api.Assertions.assertNotNull;
import static org.junit.jupiter.api.Assertions.assertThrows;
import static org.junit.jupiter.api.Assertions.assertTrue;

import java.io.BufferedReader;
import java.io.BufferedWriter;
import java.io.IOException;
import java.io.InputStreamReader;
import java.io.OutputStreamWriter;
import java.net.ConnectException;
import java.net.ServerSocket;
import java.net.Socket;
import java.net.SocketTimeoutException;
import java.nio.charset.StandardCharsets;
import java.util.List;
import java.util.concurrent.CopyOnWriteArrayList;
import java.util.concurrent.CountDownLatch;
import java.util.concurrent.TimeUnit;
import java.util.concurrent.atomic.AtomicReference;

import org.junit.jupiter.api.Test;

import com.google.gson.JsonSyntaxException;
import com.searcher.model.SearchMode;
import com.searcher.model.SearchResult;
import com.searcher.model.ServerResponse;

public class TcpClientTest {

    @Test
    void searchSendsJsonWithNewlineAndParsesResponse() throws Exception {
        // Arrange: start a fake local server on any free OS-assigned port (0)
        AtomicReference<String> receivedRequest = new AtomicReference<>();
        String fakeServerReply = """
                {"status":"ok","engineState":"READY","results":[{"file":"C:/docs/raport.txt","matchedType":"CONTENT","score":5,"line":12,"preview":"...raport c++..."}]}""";

        try (ServerSocket serverSocket = new ServerSocket(0)) {
            int port = serverSocket.getLocalPort();

            Thread serverThread = new Thread(() -> {
                try (Socket clientSocket = serverSocket.accept();
                        BufferedReader in = new BufferedReader(
                                new InputStreamReader(clientSocket.getInputStream(), StandardCharsets.UTF_8));
                        BufferedWriter out = new BufferedWriter(
                                new OutputStreamWriter(clientSocket.getOutputStream(), StandardCharsets.UTF_8))) {

                    receivedRequest.set(in.readLine());
                    out.write(fakeServerReply);
                    out.write('\n');
                    out.flush();
                } catch (IOException ignored) {
                }
            });

            // We mark the server thread as daemon (instead of user thread)
            serverThread.setDaemon(true);
            serverThread.start();

            // Act: send a search request through TcpClient (AutoCloseable)
            ServerResponse<List<SearchResult>> response;
            try (TcpClient client = new TcpClient("127.0.0.1", port)) {
                response = client.search("raport c++", SearchMode.BOTH);
            }

            // We wait at most 2000ms for server thread to die
            serverThread.join(2000);

            // Assert: verify both what the server received and what the client parsed
            assertNotNull(receivedRequest.get());

            assertTrue(receivedRequest.get().contains("\"action\":\"search\""));
            assertTrue(receivedRequest.get().contains("\"query\":\"raport c++\""));
            assertTrue(receivedRequest.get().contains("\"mode\":\"BOTH\""));

            assertTrue(response.isOk());
            assertEquals("READY", response.getEngineState());
            assertEquals(1, response.getResults().size());
            assertEquals("C:/docs/raport.txt", response.getResults().get(0).getFile());
            assertEquals("CONTENT", response.getResults().get(0).getMatchType());
        }
    }

    @Test
    void reusesConnectionAcrossMultipleRequests() throws Exception {
        // Arrange: fake local server and a list of received requests
        // We use CopyOnWriteArrayList to support concurrent changes
        List<String> receivedRequests = new CopyOnWriteArrayList<>();

        try (ServerSocket serverSocket = new ServerSocket(0)) {
            int port = serverSocket.getLocalPort();

            Thread serverThread = new Thread(() -> {
                try (Socket clientSocket = serverSocket.accept();
                        BufferedReader in = new BufferedReader(
                                new InputStreamReader(clientSocket.getInputStream(), StandardCharsets.UTF_8));
                        BufferedWriter out = new BufferedWriter(
                                new OutputStreamWriter(clientSocket.getOutputStream(), StandardCharsets.UTF_8))) {

                    String line;
                    while ((line = in.readLine()) != null) {
                        receivedRequests.add(line);
                        if (line.contains("\"status\"")) {
                            out.write("{\"status\":\"ok\",\"engineState\":\"READY\",\"indexedFiles\":42}\n");
                        } else {
                            out.write("{\"status\":\"ok\",\"engineState\":\"READY\",\"results\":[]}\n");
                        }
                        out.flush();
                    }
                } catch (IOException ignored) {
                }
            });

            serverThread.setDaemon(true);
            serverThread.start();

            // Act: Run two requests on the same server
            try (TcpClient client = new TcpClient("127.0.0.1", port)) {
                ServerResponse<Void> statusResp = client.getStatus();
                ServerResponse<List<SearchResult>> searchResp = client.search("test", SearchMode.PATH);

                // Assert: Each of the two requests is valid
                assertTrue(statusResp.isOk());
                assertEquals("READY", statusResp.getEngineState());
                assertEquals(42, statusResp.getIndexedFiles());

                assertTrue(searchResp.isOk());
                assertTrue(searchResp.getResults().isEmpty());
            }

            serverThread.join(2000);

            // Assert: Received 2 requests
            assertEquals(2, receivedRequests.size());
        }
    }

    @Test
    void throwsEngineUnavailableOnConnectException() throws Exception {
        // Arrange: Setting a port of connection
        int closedPort;
        try (ServerSocket tempSocket = new ServerSocket(0)) {
            closedPort = tempSocket.getLocalPort();
        }

        // Act: Creating a connection exception: 3000ms connect timeout ensures OS
        // finishes TCP refusal
        // (ConnectException) instead of timing out first
        try (TcpClient client = new TcpClient("127.0.0.1", closedPort, 3000, 3000)) {
            // Assert: We get EngineUnavailableException from TcpClient with cause of type
            // ConnectException
            EngineUnavailableException ex = assertThrows(EngineUnavailableException.class, client::getStatus);
            assertInstanceOf(ConnectException.class, ex.getCause());
            assertFalse(client.isConnected());
        }
    }

    @Test
    void throwsEngineUnavailableWhenServerClosesImmediately() throws Exception {
        // Arrange: Creating a fake server
        try (ServerSocket serverSocket = new ServerSocket(0)) {
            int port = serverSocket.getLocalPort();

            // Act: Close the server immediately after creating it
            Thread serverThread = new Thread(() -> {
                try (Socket ignored = serverSocket.accept()) {
                    // Close immediately without sending any response (EOF)
                } catch (IOException ignored) {
                }
            });
            serverThread.setDaemon(true);
            serverThread.start();

            try (TcpClient client = new TcpClient("127.0.0.1", port)) {
                // Assert: We get EngineUnavailableException from TcpClient
                assertThrows(EngineUnavailableException.class, client::getStatus);
                assertFalse(client.isConnected());
            }
            serverThread.join(2000);
        }
    }

    @Test
    void throwsEngineUnavailableOnReadTimeout() throws Exception {
        // Arrange: a CountDownLatch semaphore for 2 threads, to then create a read
        // timeout exception, fake server
        CountDownLatch releaseServer = new CountDownLatch(1);

        try (ServerSocket serverSocket = new ServerSocket(0)) {
            int port = serverSocket.getLocalPort();

            Thread serverThread = new Thread(() -> {
                try (Socket ignored = serverSocket.accept()) {
                    // Act: The socket is accepted, BUT, the server thread stays open
                    // and sends nothing because of releaseServer semaphore
                    // 2s timeout is a safety net so it does not hang forever when something
                    // unexpected happens
                    releaseServer.await(2, TimeUnit.SECONDS);
                } catch (IOException | InterruptedException ignored) {
                }
            });

            serverThread.setDaemon(true);
            serverThread.start();

            try (TcpClient client = new TcpClient("127.0.0.1", port, 1000, 200)) {
                // Assert: We get EngineUnavailableException from TcpClient with cause of
                // SocketTimeoutException type
                EngineUnavailableException ex = assertThrows(EngineUnavailableException.class, client::getStatus);
                assertInstanceOf(SocketTimeoutException.class, ex.getCause());
                assertFalse(client.isConnected());
            } finally {
                // We reduce releaseServer, the serverThread finally awakens and runs its
                // shutdown
                releaseServer.countDown();
            }
            serverThread.join(2000);
        }
    }

    @Test
    void throwsEngineUnavailableOnMalformedJson() throws Exception {
        // Arrange: Create a fake server
        try (ServerSocket serverSocket = new ServerSocket(0)) {
            int port = serverSocket.getLocalPort();

            Thread serverThread = new Thread(() -> {
                try (Socket clientSocket = serverSocket.accept();
                        BufferedReader in = new BufferedReader(
                                new InputStreamReader(clientSocket.getInputStream(), StandardCharsets.UTF_8));
                        BufferedWriter out = new BufferedWriter(
                                new OutputStreamWriter(clientSocket.getOutputStream(), StandardCharsets.UTF_8))) {

                    in.readLine();
                    // Act: write a string that is not of valid JSON format
                    out.write("not-valid-json\n");
                    out.flush();
                } catch (IOException ignored) {
                }
            });

            serverThread.setDaemon(true);
            serverThread.start();

            try (TcpClient client = new TcpClient("127.0.0.1", port)) {
                // Assert: We get EngineUnavailableException from TcpClient with cause of type
                // JsonSyntaxException
                EngineUnavailableException ex = assertThrows(EngineUnavailableException.class, client::getStatus);
                assertInstanceOf(JsonSyntaxException.class, ex.getCause());
            }

            serverThread.join(2000);
        }
    }

    @Test
    void closeIsIdempotentAndDisconnects() throws Exception {
        // Arrange: Create a fake server which outputs a READY engine state
        try (ServerSocket serverSocket = new ServerSocket(0)) {
            int port = serverSocket.getLocalPort();

            Thread serverThread = new Thread(() -> {
                try (Socket clientSocket = serverSocket.accept();
                        BufferedReader in = new BufferedReader(
                                new InputStreamReader(clientSocket.getInputStream(), StandardCharsets.UTF_8));
                        BufferedWriter out = new BufferedWriter(
                                new OutputStreamWriter(clientSocket.getOutputStream(), StandardCharsets.UTF_8))) {

                    while (in.readLine() != null) {
                        out.write("{\"status\":\"ok\",\"engineState\":\"READY\"}\n");
                        out.flush();
                    }
                } catch (IOException ignored) {
                }
            });

            serverThread.setDaemon(true);
            serverThread.start();

            // Act: Create a connection and try to close it twice
            TcpClient client = new TcpClient("127.0.0.1", port);
            client.getStatus();

            // Assert: Client is connected at first, and then disconnected for each closure
            // Trying to run close() twice should NOT throw an exception
            assertTrue(client.isConnected());

            client.close();
            assertFalse(client.isConnected());

            client.close();
            assertFalse(client.isConnected());

            serverThread.join(2000);
        }
    }
}
