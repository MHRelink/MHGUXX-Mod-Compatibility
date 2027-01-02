//! Inspect the real mhgu-ui Canvas commands used for the equipment HUD.
use crate::{catalog::*, icons::*};
use mhgu_ui::canvas::{Canvas, Draw, Rect};

const BLUE: u32 = 0xff7abdef;
const EMPTY: u32 = 0xff363530;

fn check_bar(c: Canvas, area: Rect, lit: usize, total: usize) {
    let Rect(x, y, w, h) = area;
    let mut cells = Vec::new();
    let mut shapes: Vec<Rect> = Vec::new();
    for draw in c.commands {
        let Draw::Fill(rect, color, _) = draw else {
            panic!("unexpected symbol")
        };
        let Rect(l, top, width, height) = rect;
        assert!(l >= x && top >= y && l + width <= x + w && top + height <= y + h);
        if color == 0xff070807 {
            assert!(width >= 8 && height >= 10);
            for &Rect(a, b, aw, bh) in &shapes {
                assert!(l > a + aw || top > b + bh || a > l + width || b > top + height);
            }
            shapes.push(rect);
        }
        if matches!(color, BLUE | EMPTY | RED | MINT) {
            cells.push(color);
        }
    }
    assert_eq!(shapes.len(), total);
    assert_eq!(cells.len(), total);
    for (i, &color) in cells.iter().enumerate() {
        assert_eq!(color, if i < lit { BLUE } else { EMPTY });
    }
}

#[test]
fn one_blue_cell_per_level_and_grey_to_tree_limit() {
    assert_eq!((tree(332).name, cap(332)), ("剑王", 4));
    for t in 1..=348 {
        let limit = cap(t) as usize;
        assert!(limit <= 7);
        for n in 0..=limit + 1 {
            // Wide smithy, narrow picker, bottom preview and single-line list.
            for width in [106, 84, limit as i32 * 14] {
                let r = Rect(16, 23, width, 18);
                let mut c = Canvas::default();
                level_bar(&mut c, r, n, limit);
                check_bar(c, r, n.min(limit), if n == 0 { 0 } else { limit })
            }
        }
    }
}

#[test]
fn both_comparison_layouts_leave_missing_skills_blank() {
    for (width, height) in [(180, 47), (224, 44)] {
        for (before, after) in [(0, 0), (0, 2), (1, 0), (3, 2), (1, 7), (7, 7)] {
            let mut canvas = Canvas::default();
            comparison_levels(&mut canvas, Rect(0, 0, width, height), 225, before, after);
            let mut halves = [Canvas::default(), Canvas::default()];
            let levels = [before, after];
            let mut labels = [0, 0];
            for cmd in canvas.commands {
                match &cmd {
                    Draw::Text { at, text, .. } => {
                        let side = usize::from(at[0] >= width as f32 * 0.5);
                        assert_eq!(text, &format!("Lv.{}", levels[side]));
                        labels[side] += 1;
                    }
                    Draw::Fill(rect, _, _) => {
                        let side = usize::from(rect.0 >= width / 2);
                        halves[side].commands.push(cmd);
                    }
                    _ => panic!("unexpected drawing in level column"),
                }
            }
            for (i, half) in halves.into_iter().enumerate() {
                let area = Rect(i as i32 * width / 2, 0, width / 2, height);
                assert_eq!(labels[i], usize::from(levels[i] > 0));
                if levels[i] == 0 {
                    assert!(half.commands.is_empty());
                } else {
                    check_bar(half, area, levels[i], 7);
                }
            }
        }
    }
    let mut removed = Canvas::default();
    meter(&mut removed, 0, 0, 0, 2, 7);
    assert!(removed.commands.is_empty());
}

#[test]
fn sword_king_preview_matches_the_forge_at_level_two() {
    let mut comparison = Canvas::default();
    let mut forge = Canvas::default();
    let area = Rect(0, 0, 56, 11);
    let limit = cap(332) as usize;
    level_bar(&mut comparison, area, 2, limit);
    meter(&mut forge, 1, 0, 2, 2, limit);
    check_bar(comparison, area, 2, 4);
    check_bar(forge, area, 2, 4);
}
