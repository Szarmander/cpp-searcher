package com.searcher;

import com.google.gson.Gson;

import javax.swing.JFrame;
import javax.swing.JLabel;
import javax.swing.SwingConstants;
import javax.swing.SwingUtilities;
import java.util.Map;

public class Main {
    public static void main(String[] args) {
        String json = new Gson().toJson(Map.of(
                "app", "Searcher Frontend (Java Swing)",
                "os", System.getProperty("os.name"),
                "status", "ok"
        ));
        System.out.println(json);

        SwingUtilities.invokeLater(() -> {
            JFrame frame = new JFrame("Searcher — Test środowiska");
            frame.setDefaultCloseOperation(JFrame.EXIT_ON_CLOSE);
            frame.setSize(420, 180);
            frame.setLocationRelativeTo(null);
            frame.add(new JLabel("Java Swing + Gson działają (" + System.getProperty("os.name") + ")",
                    SwingConstants.CENTER));
            frame.setVisible(true);
        });
    }
}
