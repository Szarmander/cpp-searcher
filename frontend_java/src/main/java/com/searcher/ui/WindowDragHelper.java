package com.searcher.ui;

import javafx.event.EventTarget;
import javafx.scene.Node;
import javafx.scene.control.ButtonBase;
import javafx.scene.control.ScrollBar;
import javafx.scene.control.TextInputControl;
import javafx.stage.Stage;

// WindowDragHelper allows to drag windows by clicking any non-interactive background area
// (since we have a transparent frameless window)
public class WindowDragHelper {
    private WindowDragHelper() {
    }

    public static void makeDraggable(Node dragArea, Stage stage) {
        final double[] offset = new double[2];
        final boolean[] dragging = new boolean[1];

        dragArea.setOnMousePressed(e -> {
            if (isInteractiveTarget(e.getTarget())) {
                dragging[0] = false;
                return;
            }
            dragging[0] = true;
            offset[0] = e.getSceneX();
            offset[1] = e.getSceneY();
        });

        dragArea.setOnMouseDragged(e -> {
            if (!dragging[0]) return;
            stage.setX(e.getScreenX() - offset[0]);
            stage.setY(e.getScreenY() - offset[1]);
        });

        dragArea.setOnMouseReleased(e -> dragging[0] = false);
    }

    private static boolean isInteractiveTarget(EventTarget target) {
        if (!(target instanceof Node node)) return false;
        Node current = node;

        while (current != null) {
            if (current instanceof ButtonBase
                    || current instanceof TextInputControl
                    || current instanceof ScrollBar) {
                return true;
            }
            current = current.getParent();
        }

        return false;
    }

}
