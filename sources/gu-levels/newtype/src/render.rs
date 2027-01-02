// Thin Relink adapter for the no_std mhgu-ui Canvas. All geometry and hit
// regions are in design coordinates. Game interaction happens on the next
// controller tick, never from the HUD callback.
use crate::abi::*;
use mhgu_ui::{
    canvas::{Canvas, Draw, Point, Rect},
    pointer::Viewport,
};
pub fn reset_pointer() {
    crate::gesture::reset()
}
fn mix(a: u32, b: u32, t: u32, n: u32) -> u32 {
    let mut color = 0;
    for bit in [0, 8, 16, 24] {
        color |= ((((a >> bit) & 255) * (n - t) + ((b >> bit) & 255) * t) / n) << bit
    }
    color
}
struct Screen(Viewport);
impl Screen {
    fn pt(&self, p: Point) -> Point {
        [
            self.0.origin[0] + p[0] * self.0.scale,
            self.0.origin[1] + p[1] * self.0.scale,
        ]
    }
    fn rec(&self, x: f32, y: f32, r: f32, b: f32, col: u32) {
        let [l, t] = self.pt([x, y]);
        let [r, b] = self.pt([r, b]);
        unsafe {
            rm_hud_rect(l, t, r, b, col.rotate_left(8), 0.);
        }
    }
    fn tri(&self, a: Point, b: Point, c: Point, tint: u32) {
        let [x, y] = self.pt(a);
        let [u, v] = self.pt(b);
        let [k, l] = self.pt(c);
        unsafe {
            rm_hud_triangle(x, y, u, v, k, l, tint.rotate_left(8));
        }
    }
    fn line(&self, a: Point, b: Point, col: u32, width: f32) {
        let dx = b[0] - a[0];
        let dy = b[1] - a[1];
        let half = width.max(0.8 / self.0.scale) * 0.5;
        if dx == 0. || dy == 0. {
            self.rec(
                a[0].min(b[0]) - half,
                a[1].min(b[1]) - half,
                a[0].max(b[0]) + half,
                a[1].max(b[1]) + half,
                col,
            );
            return;
        }
        let k = half / (dx.abs().max(dy.abs()) + 0.36 * dx.abs().min(dy.abs()));
        let (l, t) = (-dy * k, dx * k);
        let v = [
            [a[0] + l, a[1] + t],
            [b[0] + l, b[1] + t],
            [b[0] - l, b[1] - t],
            [a[0] - l, a[1] - t],
        ];
        self.tri(v[0], v[1], v[2], col);
        self.tri(v[0], v[2], v[3], col);
    }
    fn command(&self, d: &Draw) {
        match d {
            Draw::Fill(Rect(x, y, w, h), left, right) => {
                let n = if left == right {
                    1
                } else {
                    ((*w as u32) / 14).clamp(6, 40)
                };
                let mut last = *x as f32;
                for k in 1..=n {
                    let r = *x as f32 + *w as f32 * k as f32 / n as f32;
                    self.rec(
                        last,
                        *y as f32,
                        r,
                        (y + h) as f32,
                        mix(*left, *right, k - 1, n.saturating_sub(1).max(1)),
                    );
                    last = r
                }
            }
            Draw::Path {
                points,
                color,
                width,
                closed,
            } => {
                if *width > 0. {
                    for w in points.windows(2) {
                        self.line(w[0], w[1], *color, *width)
                    }
                    if *closed {
                        self.line(points[points.len() - 1], points[0], *color, *width)
                    }
                } else {
                    for i in 1..points.len() - 1 {
                        self.tri(points[0], points[i], points[i + 1], *color)
                    }
                }
            }
            Draw::Text {
                at,
                size,
                color,
                text,
            } => {
                if text.is_empty() {
                    return;
                }
                let [x, y] = self.pt(*at);
                let s = size * self.0.scale;
                let n = text.floor_char_boundary(text.len().min(400));
                unsafe {
                    rm_hud_text(x, y, s, color.rotate_left(8), text.as_ptr(), n);
                }
            }
        }
    }
}
pub fn overlay(w: f32, h: f32, c: &Canvas) {
    let s = Screen(Viewport::fit(w, h));
    if s.0.scale > 0. {
        for cmd in &c.commands {
            s.command(cmd)
        }
    }
}
pub fn draw(w: f32, h: f32, c: &Canvas) {
    let s = Screen(Viewport::fit(w, h));
    if s.0.scale <= 0. {
        return;
    }
    unsafe {
        rm_hud_rect(0., 0., w, h, 0x100e09c9, 0.);
    }
    for cmd in &c.commands {
        s.command(cmd)
    }
    crate::gesture::draw(c, s.0, w, h)
}
