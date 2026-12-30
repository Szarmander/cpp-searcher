package com.searcher.renderer;

import javafx.scene.text.Text;
import javafx.scene.text.TextFlow;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;
import java.util.regex.PatternSyntaxException;

public class HighlightHelper {
    // We use a private constructor, because this class is only a helper class with static methods
    private HighlightHelper() {
    }

    public static TextFlow buildHighlightedTextFlow(
            String text,
            String query,
            boolean isRegex,
            String normalStyleClass,
            String matchStyleClass
    ) {
        TextFlow flow = new TextFlow();
        if (text == null || text.isEmpty()) {
            return flow;
        }

        Pattern pattern = buildPattern(query, isRegex);
        if (pattern == null) {
            flow.getChildren().add(styledText(text, normalStyleClass));
            return flow;
        }

        Matcher matcher = pattern.matcher(text);
        int lastEnd = 0;

        while (matcher.find()) {
            // Guard against zero-length regex matches
            if (matcher.start() == matcher.end()) continue;

            if (matcher.start() > lastEnd) {
                flow.getChildren().add(styledText(text.substring(lastEnd, matcher.start()), normalStyleClass));
            }

            flow.getChildren().add(styledText(text.substring(matcher.start(), matcher.end()), matchStyleClass));
            lastEnd = matcher.end();
        }

        if (lastEnd < text.length()) {
            flow.getChildren().add(styledText(text.substring(lastEnd), normalStyleClass));
        }

        return flow;
    }

    private static Pattern buildPattern(String query, boolean isRegex) {
        if (query == null || query.isBlank()) return null;
        try {
            if (isRegex) {
                return Pattern.compile(query.trim(), Pattern.CASE_INSENSITIVE | Pattern.UNICODE_CASE);
            }

            // We split by any whitespace character
            String[] rawTokens = query.trim().split("\\s+");
            List<String> quoted = new ArrayList<>();
            for (String token : rawTokens) {
                if (!token.isBlank()) {
                    quoted.add(Pattern.quote(token));
                }
            }

            if (quoted.isEmpty()) return null;
            return Pattern.compile(String.join("|", quoted), Pattern.CASE_INSENSITIVE | Pattern.UNICODE_CASE);
        } catch (PatternSyntaxException e) {
            return null;
        }
    }

    private static Text styledText(String content, String styleClass) {
        Text textNode = new Text(content);
        if (styleClass != null && !styleClass.isBlank()) {
            textNode.getStyleClass().add(styleClass);
        }

        return textNode;
    }

}
