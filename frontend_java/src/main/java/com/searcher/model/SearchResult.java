package com.searcher.model;

import java.util.Objects;

import com.google.gson.annotations.SerializedName;

public class SearchResult {
    @SerializedName(value = "file", alternate = { "filePath" })
    private String file;

    @SerializedName(value = "matchType", alternate = { "matchedType" })
    private String matchType;

    private int score;
    private int line;
    private String preview;

    public SearchResult() {
        this.file = "";
        this.matchType = "BOTH";
        this.score = 0;
        this.line = 0;
        this.preview = "";
    }

    public SearchResult(String file, String matchType, int score, int line, String preview) {
        this.file = file;
        this.matchType = matchType;
        this.score = score;
        this.line = line;
        this.preview = preview;
    }

    public String getFile() {
        return this.file;
    }

    public String getMatchType() {
        return this.matchType;
    }

    public int getScore() {
        return this.score;
    }

    public int getLine() {
        return this.line;
    }

    public String getPreview() {
        return this.preview;
    }

    @Override
    public int hashCode() {
        return Objects.hash(this.file, this.matchType, this.score, this.line, this.preview);
    }

    @Override
    public boolean equals(Object obj) {
        if (this == obj) return true;
        if (!(obj instanceof SearchResult other)) return false;

        return score == other.score
            && line == other.line
            && Objects.equals(file, other.getFile())
            && Objects.equals(matchType, other.getMatchType())
            && Objects.equals(preview, other.getPreview());
    }

    @Override
    public String toString() {
        return "SearchResult [file=" + this.getFile() + ", matchType=" + this.getMatchType() + ", score=" + this.getScore() + ", line=" + this.getLine()
                + ", preview=" + this.getPreview() + "]";
    }
}
