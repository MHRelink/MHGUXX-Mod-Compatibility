//! Relink API Mod pointers use normalized full-window coordinates. Read
//! snapshots rather than draining the event queue shared with other mods.
use crate::{abi::*, controller::*};
use mhgu_ui::{
    canvas::{Canvas, Point},
    pointer::{Target, Viewport},
};

#[derive(Clone, Copy, PartialEq)]
pub enum Input {
    Key(u32),
    Equip(usize, usize),
    List(usize),
    Skill(usize),
}
#[derive(Clone, Copy)]
struct Drag {
    id: [f64; 2],
    start: Point,
    last: Point,
    down: Option<Target>,
    view: u8,
    modal: u8,
    cursor: usize,
    skill: usize,
    socket: usize,
    dragging: bool,
    frames: u16,
}
struct Pad {
    areas: [i32; 6],
    window: Point,
    finger: Option<Drag>,
    wait_release: bool,
    mouse: u32,
    intent: Option<Input>,
    suppress: u8,
    stick: u32,
    repeat: u8,
}
impl Pad {
    const NEW: Self = Self {
        areas: [0; 6],
        window: [0.; 2],
        finger: None,
        wait_release: true,
        mouse: 0,
        intent: None,
        suppress: 0,
        stick: 0,
        repeat: 0,
    };
    fn remove(&mut self) {
        for h in &mut self.areas {
            if *h > 0 {
                unsafe { rm_touch_button_remove(*h) };
                *h = 0;
            }
        }
    }
    fn resize(&mut self, v: Viewport, w: f32, h: f32) {
        if self.window == [w, h] {
            return;
        }
        if self.window == [0.; 2] {
            unsafe { rm_input_mouse_free(1) }
        }
        self.remove();
        self.window = [w, h];
        self.finger = None;
        self.wait_release = true;
        self.intent = None;
        // Capture only while the panel is active. The six overlapping
        // circles cover the design area including the lower virtual keys.
        for (i, handle) in self.areas.iter_mut().enumerate() {
            let x = (v.origin[0] + ((i % 3) as f32 + 0.5) * (1280. / 3.) * v.scale) / w;
            let y = (v.origin[1] + ((i / 3) as f32 + 0.5) * 360. * v.scale) / h;
            *handle = unsafe {
                rm_touch_button_add(
                    b"gu-levels".as_ptr(),
                    9,
                    core::ptr::null(),
                    0,
                    x as f64,
                    y as f64,
                    (584. * v.scale / h).clamp(0.02, 0.9) as f64,
                    0.,
                    0,
                    1,
                )
            };
        }
    }
    fn read(&mut self, c: &Canvas, v: Viewport, w: f32, h: f32, u: &State) {
        self.resize(v, w, h);
        let pt = |x: f64, y: f64| {
            [
                (x as f32 * w - v.origin[0]) / v.scale,
                (y as f32 * h - v.origin[1]) / v.scale,
            ]
        };
        let mut points = [[0.; 8]; 10];
        let n = unsafe { rm_touch_points(points.as_mut_ptr().cast(), 10) }.clamp(0, 10) as usize;
        let mut release = None;
        let mut cancel = n > 1;
        for &handle in &self.areas {
            if handle <= 0 {
                continue;
            }
            let mut a = [0.; 6];
            let mut fingers = 0;
            let flags = unsafe { rm_touch_button_state2(handle, a.as_mut_ptr(), &mut fingers) };
            if flags < 0 {
                continue;
            }
            cancel |= flags & 8 != 0 || fingers > 1;
            if flags & 4 != 0 {
                release = Some((pt(a[2], a[3]), pt(a[0], a[1]), flags & 2 != 0));
            }
        }
        let (mut x, mut y, mut b, mut inside, mut dx, mut dy) = (0., 0., 0, 0, 0., 0.);
        unsafe { rm_input_mouse(&mut x, &mut y, &mut b, &mut inside, &mut dx, &mut dy) };
        let right = b & !self.mouse & 4 != 0 && inside != 0;
        self.mouse = b;
        if n > 0 || release.is_some() || self.finger.is_some() {
            self.suppress = 3
        }
        if self.wait_release || cancel {
            self.wait_release = n > 0;
            self.finger = None;
            self.intent = None;
            return;
        }
        if right && n == 0 {
            self.intent = Some(Input::Key(B));
            self.finger = None;
            return;
        }
        if n == 1 {
            let [id, source, x, y, sx, sy, _, _] = points[0];
            let last = pt(x, y);
            let drag = self
                .finger
                .get_or_insert_with(|| Drag::new([id, source], pt(sx, sy), c, u));
            if drag.id != [id, source] || drag.view != u.view || drag.modal != u.modal {
                self.finger = None;
                self.wait_release = true;
                return;
            }
            if let Some(next) = drag.motion(last, u, c, false) {
                self.intent = Some(next)
            }
        } else if let Some(mut drag) = self.finger.take() {
            if drag.view != u.view || drag.modal != u.modal {
                return;
            }
            let end = release.map_or(drag.last, |(_, p, _)| p);
            if let Some(next) = drag.motion(end, u, c, true) {
                self.intent = Some(next)
            }
        } else if let Some((start, end, true)) = release {
            // Quick clicks can begin and end between two HUD frames.
            self.intent = Drag::new([0., 0.], start, c, u).motion(end, u, c, true);
        }
    }
    fn input(&mut self, raw: u32) -> Input {
        if let Some(x) = self.intent.take() {
            return x;
        }
        if self.suppress > 0 || self.finger.is_some() {
            self.suppress = self.suppress.saturating_sub(1);
            self.stick = 0;
            return Input::Key(0);
        }
        let (mut x, mut y, mut rx, mut ry) = (0., 0., 0., 0.);
        unsafe { rm_input_sticks(&mut x, &mut y, &mut rx, &mut ry) };
        let threshold = if self.stick == 0 { 0.53 } else { 0.38 };
        let dir = if x.abs().max(y.abs()) < threshold {
            0
        } else if x.abs() > y.abs() {
            if x < 0. { LEFT } else { RIGHT }
        } else if y > 0. {
            UP
        } else {
            DOWN
        };
        if dir == 0 {
            self.stick = 0;
            return Input::Key(raw);
        }
        // Some GU controllers already synthesize a direction from a stick.
        // Use a single repeat clock, never two increments for one movement.
        let fire = dir != self.stick || self.repeat == 0;
        self.repeat = if dir != self.stick {
            20
        } else if self.repeat == 0 {
            5
        } else {
            self.repeat - 1
        };
        self.stick = dir;
        Input::Key(if raw & !0xf0 != 0 {
            raw & !0xf0
        } else if fire {
            dir
        } else {
            0
        })
    }
}
impl Drag {
    fn new(id: [f64; 2], start: Point, c: &Canvas, u: &State) -> Self {
        Self {
            id,
            start,
            last: start,
            down: c.hits.at(start),
            view: u.view,
            modal: u.modal,
            cursor: u.cursor,
            skill: u.skill,
            socket: u.socket,
            dragging: false,
            frames: 0,
        }
    }
    fn motion(&mut self, p: Point, u: &State, c: &Canvas, up: bool) -> Option<Input> {
        self.last = p;
        let dx = p[0] - self.start[0];
        let dy = p[1] - self.start[1];
        self.frames = self.frames.saturating_add(1);
        self.dragging |= dx.abs().max(dy.abs()) > 12.;
        if !self.dragging {
            if c.hits.at(p) != self.down {
                return None;
            }
            let Target::Button(k) = self.down? else {
                return None;
            };
            if matches!(k, UP | DOWN | LEFT | RIGHT) && u.modal == 0 {
                return (self.frames == 1 || (!up && self.frames >= 23 && self.frames % 5 == 3))
                    .then_some(Input::Key(k));
            }
            return up.then_some(Input::Key(k));
        }
        // Once movement crosses the threshold, a release can only focus
        // or scroll. It cannot equip, craft, remove, sell or confirm.
        if u.modal != 0 {
            return None;
        }
        let [x, y] = self.start;
        if y < 67. || y > 658. {
            return None;
        }
        let shifted = |pos: usize, by: i32, count: usize| {
            (pos as i32 + by).clamp(0, count.saturating_sub(1) as i32) as usize
        };
        let steps = |d: f32, h: f32| ((d + if d < 0. { -h * 0.5 } else { h * 0.5 }) / h) as i32;
        if matches!(self.view, SMITH | GEMS | SALE | CHARMS) {
            if u.len == 0 {
                return None;
            }
            let by = if dx.abs() > dy.abs() * 1.35 {
                steps(-dx, 157.) * PAGE as i32
            } else {
                steps(-dy, 47.)
            };
            let i = shifted(self.cursor, by, u.len);
            return (i != u.cursor).then_some(Input::List(i));
        }
        if self.view == TREE || x >= 889. {
            if u.skill_len == 0 {
                return None;
            }
            let by = if dx.abs() > dy.abs() * 1.35 {
                steps(-dx, 155.) * SKILLS as i32
            } else {
                steps(-dy, 56.)
            };
            let i = shifted(self.skill, by, u.skill_len);
            return (i != u.skill).then_some(Input::Skill(i));
        }
        if matches!(self.view, GEAR | DETAIL | STATS) {
            let part = (((p[1] - 134.) / 71.) as i32).clamp(0, 6) as usize;
            let socket = if x < 416. && p[0] >= 216. {
                (((p[0] - 217.) / 60.) as i32).clamp(0, 2) as usize
            } else if x >= 416. {
                shifted(self.socket, steps(dx, 93.), 3)
            } else {
                self.socket
            };
            if (part, socket) != (u.part, u.socket) {
                return Some(Input::Equip(part, socket));
            }
        }
        None
    }
}
static mut PAD: Pad = Pad::NEW;
fn pad() -> &'static mut Pad {
    unsafe { &mut *core::ptr::addr_of_mut!(PAD) }
}
pub fn draw(c: &Canvas, v: Viewport, w: f32, h: f32) {
    pad().read(c, v, w, h, state())
}
pub fn input(raw: u32) -> Input {
    pad().input(raw)
}
pub fn reset() {
    let k = pad();
    if k.window != [0.; 2] {
        k.remove();
        unsafe { rm_input_mouse_free(0) }
    }
    *k = Pad::NEW
}
