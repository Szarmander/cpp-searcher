package com.searcher.ui;

import javafx.scene.shape.FillRule;
import javafx.scene.shape.SVGPath;

public class IconFactory {
    private static final String OPEN_ICON = "M6.364 13.5a.5.5 0 0 0 .5.5H13.5a1.5 1.5 0 0 0 1.5-1.5v-10A1.5 1.5 0 0 0 13.5 1h-10A1.5 1.5 0 0 0 2 2.5v6.636a.5.5 0 1 0 1 0V2.5a.5.5 0 0 1 .5-.5h10a.5.5 0 0 1 .5.5v10a.5.5 0 0 1-.5.5H6.864a.5.5 0 0 0-.5.5 " + "M11 5.5a.5.5 0 0 0-.5-.5h-5a.5.5 0 0 0 0 1h3.793l-8.147 8.146a.5.5 0 0 0 .708.708L10 6.707V10.5a.5.5 0 0 0 1 0z";
    private static final String FOLDER_ICON = "M.54 3.87.5 3a2 2 0 0 1 2-2h3.672a2 2 0 0 1 1.414.586l.828.828A2 2 0 0 0 9.828 3h3.982a2 2 0 0 1 1.992 2.181l-.637 7A2 2 0 0 1 13.174 14H2.826a2 2 0 0 1-1.991-1.819l-.637-7a2 2 0 0 1 .342-1.31zM2.19 4a1 1 0 0 0-.996 1.09l.637 7a1 1 0 0 0 .995.91h10.348a1 1 0 0 0 .995-.91l.637-7A1 1 0 0 0 13.81 4zm4.69-1.707A1 1 0 0 0 6.172 2H2.5a1 1 0 0 0-1 .981l.006.139q.323-.119.684-.12h5.396z";
    private static final String TERMINAL_ICON = "M6 9a.5.5 0 0 1 .5-.5h3a.5.5 0 0 1 0 1h-3A.5.5 0 0 1 6 9M3.854 4.146a.5.5 0 1 0-.708.708L4.793 6.5 3.146 8.146a.5.5 0 1 0 .708.708l2-2a.5.5 0 0 0 0-.708z";
    private static final String TEXT_LINES_ICON = "M2 12.5a.5.5 0 0 1 .5-.5h7a.5.5 0 0 1 0 1h-7a.5.5 0 0 1-.5-.5m0-3a.5.5 0 0 1 .5-.5h11a.5.5 0 0 1 0 1h-11a.5.5 0 0 1-.5-.5m0-3a.5.5 0 0 1 .5-.5h7a.5.5 0 0 1 0 1h-7a.5.5 0 0 1-.5-.5m0-3a.5.5 0 0 1 .5-.5h11a.5.5 0 0 1 0 1h-11a.5.5 0 0 1-.5-.5";
    private static final String SEARCH_ICON = "M11.742 10.344a6.5 6.5 0 1 0-1.397 1.398h-.001q.044.06.098.115l3.85 3.85a1 1 0 0 0 1.415-1.414l-3.85-3.85a1 1 0 0 0-.115-.1zM12 6.5a5.5 5.5 0 1 1-11 0 5.5 5.5 0 0 1 11 0";
    private static final String REFRESH_ICON = "M8 3a5 5 0 1 0 4.546 2.914.5.5 0 0 1 .908-.417A6 6 0 1 1 8 2z " + "M8 4.466V.534a.25.25 0 0 1 .41-.192l2.36 1.966c.12.1.12.284 0 .384L8.41 4.658A.25.25 0 0 1 8 4.466";
    private static final String WRENCH_ICON = "M.102 2.223A3.004 3.004 0 0 0 3.78 5.897l6.341 6.252A3.003 3.003 0 0 0 13 16a3 3 0 1 0-.851-5.878L5.897 3.781A3.004 3.004 0 0 0 2.223.1l2.141 2.142L4 4l-1.757.364z";
    private static final String CLOSE_ICON = "M2.146 2.854a.5.5 0 1 1 .708-.708L8 7.293l5.146-5.147a.5.5 0 0 1 .708.708L8.707 8l5.147 5.146a.5.5 0 0 1-.708.708L8 8.707l-5.146 5.147a.5.5 0 0 1-.708-.708L7.293 8z";
    private static final String MINIMIZE_ICON = "M2 8a.5.5 0 0 1 .5-.5h11a.5.5 0 0 1 0 1h-11A.5.5 0 0 1 2 8";

    private IconFactory() {
    }

    private static SVGPath create(String svgContent, String styleClass, double scale, boolean evenOdd) {
        SVGPath icon = new SVGPath();
        icon.setContent(svgContent);
        if (evenOdd) {
            icon.setFillRule(FillRule.EVEN_ODD);
        }

        icon.setScaleX(scale);
        icon.setScaleY(scale);
        icon.getStyleClass().add(styleClass);
        return icon;
    }

    public static SVGPath openIcon() {
        return create(OPEN_ICON, "card-action-icon", 0.85, true);
    }

    public static SVGPath folderIcon() {
        return create(FOLDER_ICON, "card-action-icon", 0.85, false);
    }

    public static SVGPath pathIcon() {
        return create(TERMINAL_ICON, "card-type-icon", 0.9, false);
    }

    public static SVGPath contentIcon() {
        return create(TEXT_LINES_ICON, "card-type-icon", 0.9, false);
    }

    public static SVGPath searchIcon(double scale) {
        return create(SEARCH_ICON, "search-icon", scale, false);
    }

    public static SVGPath refreshIcon() {
        return create(REFRESH_ICON, "toolbar-icon", 0.85, true);
    }

    public static SVGPath wrenchIcon(double scale) {
        return create(WRENCH_ICON, "welcome-icon", scale, false);
    }

    public static SVGPath closeIcon() {
        return create(CLOSE_ICON, "window-ctrl-icon", 0.75, false);
    }

    public static SVGPath minimizeIcon() {
        return create(MINIMIZE_ICON, "window-ctrl-icon", 0.75, false);
    }
}
