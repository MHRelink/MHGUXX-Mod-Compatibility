use relink_gu::grip_track::{Bank, Request};
use std::{
    env, fs,
    io::{self, Write},
};
fn main() {
    let mut json: serde_json::Value =
        serde_json::from_slice(&fs::read(env::args().nth(1).unwrap()).unwrap()).unwrap();
    let toa = json["monsters"]
        .as_array_mut()
        .unwrap()
        .iter_mut()
        .find(|m| m["id"] == 150)
        .unwrap();
    let bank: Bank = serde_json::from_value(toa["controller"]["reaction_tracks"].take()).unwrap();
    let mut out = io::BufWriter::new(io::stdout().lock());
    for (i, n) in [79, 179, 113, 177, 11, 117].into_iter().enumerate() {
        let track = i as u32 + 190;
        let mut req = Request {
            track,
            sample: 0.,
            yaw: 0.,
            weight: 1.,
        };
        for (yaw, w) in [(0., 1.), (90., 0.75), (-73., 0.375)] {
            req.yaw = yaw;
            req.weight = w;
            for k in 0..2 * n + 2 {
                req.sample = k as f32 / 2.;
                let joints = bank.sample(req);
                if k >= 2 * n && track != 191 && track != 194 {
                    assert!(joints.is_none());
                    continue;
                }
                let joints = joints.unwrap();
                assert_eq!(joints.len(), 19);
                for (j, q) in joints {
                    assert_eq!(q.weight, w);
                    out.write_all(&j.to_le_bytes()).unwrap();
                    for f in q.rotation.into_iter().chain(q.offset) {
                        out.write_all(&f.to_le_bytes()).unwrap();
                    }
                }
            }
        }
    }
}
