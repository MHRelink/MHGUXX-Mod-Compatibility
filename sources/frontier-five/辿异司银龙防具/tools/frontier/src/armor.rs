// Retarget only the selected armor onto the corresponding GU player's bind pose.
// There are no stock draw calls or stock geometry in the output.
use anyhow::{Context, Result, ensure};
use glam::Mat4;
use mhfz_resource::{
    fmod::Fmod,
    image,
    model::{TextureV, extract_mesh},
    pac,
    rig::Rig,
};
use mhgu_resource::{
    arc::{self, Asset},
    model::{self, Bone},
    mrl, tex,
};
use std::{collections::BTreeMap, fs, path::Path};

fn read_arc(p: &Path, kind: u32) -> Result<Vec<u8>> {
    let raw = fs::read(p).with_context(|| p.display().to_string())?;
    arc::entries(&raw)?
        .into_iter()
        .find(|e| e.kind == kind)
        .context("missing GU resource")?
        .unpack()
}
fn read32(v: &[u8], pos: usize) -> u32 {
    u32::from_le_bytes(v[pos..pos + 4].try_into().unwrap())
}
fn skeleton(v: &[u8]) -> Result<(Vec<Bone>, Vec<u8>, Vec<u8>)> {
    ensure!(v.starts_with(b"MOD\0\xd4\0"), "expected GU 1.4 skeleton");
    let n = u16::from_le_bytes(v[6..8].try_into()?) as usize;
    let start = read32(v, 36) as usize;
    ensure!(n > 0 && n <= 255 && start + 152 * n + 256 <= v.len());
    let mut bones = Vec::<Bone>::new();
    let mut ids = Vec::new();
    let mut mirrors = Vec::new();
    for i in 0..n {
        let row = &v[start + i * 24..];
        ids.push(row[0]);
        mirrors.push(row[2]);
        let parent = (row[1] != 255).then_some(row[1]);
        let base = start + 24 * n + i * 64;
        let local = Mat4::from_cols_array(&std::array::from_fn(|k| {
            f32::from_bits(read32(v, base + 4 * k))
        }));
        let world = if let Some(p) = parent {
            bones.get(p as usize).context("invalid bone order")?.world * local
        } else {
            local
        };
        bones.push(Bone {
            local,
            world,
            parent,
        });
    }
    Ok((bones, ids, mirrors))
}

fn bind(part: &str, source: usize) -> Result<u8> {
    // Frontier FMOD/FSKL local indices to logical GU hunter joint IDs.
    let mapping: &[u8] = match part {
        "helm" => &[2, 2, 3, 4],
        "body" => &[0, 0, 1, 2, 5, 6, 9, 10, 3, 4],
        "arm" => &[2, 2, 5, 6, 7, 8, 9, 10, 11, 12],
        "wst" => &[0, 0, 1, 14, 15, 17, 18, 0, 14, 15, 0, 17, 18, 0, 0, 0],
        "leg" => &[0, 0, 0, 14, 15, 16, 17, 18, 19, 0],
        _ => anyhow::bail!("unknown armor part"),
    };
    mapping.get(source).copied().context("unmapped source bone")
}

pub fn export(
    dat: &Path,
    nx: &Path,
    dest: &Path,
    gender: &str,
    part: &str,
    id: u16,
    block: &[u8],
) -> Result<()> {
    let dir = dest.join(format!("arc/player/com/hzx/{gender}/{id}"));
    fs::create_dir_all(&dir)?;
    let name = format!("player\\mod\\hzx\\{gender}\\{gender}_{part}{id}");
    let raw = pac::member(block, 0)?;
    let rig = Rig::parse(&pac::member(block, 1)?)?;
    let model = Fmod::parse(&raw)?;
    ensure!(model.objects().count() == 1);
    let mut mesh = extract_mesh(
        model.objects().next().unwrap(),
        Some(&rig),
        TextureV::Source,
    )?;
    let (bones, ids, mirrors) = skeleton(&read_arc(
        &nx.join(format!("arc/player/com/{gender}/001/{part}.arc")),
        arc::MODEL,
    )?)?;
    let template = read_arc(&nx.join("arc/player/com/m/008/arm.arc"), arc::MATERIAL)?;
    for v in &mut mesh.vertices {
        let mut active = BTreeMap::<u8, f32>::new();
        let mut offset = 0.;
        for (b, weight) in v.bones.into_iter().zip(v.weights) {
            if weight <= 0. {
                continue;
            }
            let logical = bind(part, b as usize)?;
            let target = ids
                .iter()
                .position(|&n| n == logical)
                .context("missing native joint")?;
            *active.entry(target as u8).or_default() += weight;
            // Neck and shoulders are slightly higher in GU. Match both sides of each seam.
            if part != "wst" && part != "leg" {
                offset +=
                    weight * (bones[target].world.w_axis.y - rig.joints[b as usize].world.w_axis.y);
            }
        }
        v.position.y += offset;
        if part == "wst" {
            // Frontier's trailing plates have private chains. Share each plate between the
            // pelvis and the thigh on that side, keeping its rigid top edge on the belt.
            let hip = ids.iter().position(|&k| k == 0).unwrap() as u8;
            // Some centerline vertices have weights on both legs. Preserve
            // both contributions instead of assigning them to the last leg.
            for (thigh, calf) in [(14, 15), (17, 18)] {
                let joint = ids
                    .iter()
                    .position(|&id| id == thigh)
                    .context("missing thigh")? as u8;
                let mut weight = 0.;
                for (idx, w) in &mut active {
                    if [thigh, calf].contains(&ids[*idx as usize]) {
                        weight += *w;
                        *w = 0.;
                    }
                }
                if weight > 0. {
                    *active.entry(hip).or_default() += weight * 0.58;
                    *active.entry(joint).or_default() += weight * 0.42;
                }
            }
        }
        let mut influences = active
            .into_iter()
            .filter(|(_, w)| *w > 0.)
            .collect::<Vec<_>>();
        influences.sort_by(|a, b| b.1.total_cmp(&a.1));
        ensure!(!influences.is_empty() && influences.len() <= 4);
        v.bones = [influences[0].0; 4];
        v.weights = [0.; 4];
        for (k, (joint, weight)) in influences.into_iter().enumerate() {
            v.bones[k] = joint;
            v.weights[k] = weight;
        }
    }
    let mut images = vec![image::decode(&pac::member(block, 2)?)?];
    if part == "body" {
        let bank = fs::read(dat.join(format!("parts/{gender}00/{gender}_skin.txb")))?;
        images.push(image::decode(&pac::member(&bank, 0)?)?);
    }
    if part == "helm" {
        let bank = fs::read(dat.join(format!("extend/{gender}00_hair.abn")))?;
        let hair = pac::decode(pac::mha_member(&bank, &format!("{gender}_hair000.bin"))?.to_vec())?;
        images.push(image::decode(&pac::member(&hair, 2)?)?);
    }
    let mut paths = vec![];
    let mut assets = Vec::new();
    let mut mats = Vec::new();
    let mut strips = BTreeMap::new();
    for (i, indices) in mesh.strips {
        let im = match (part, i) {
            ("body", 1) | ("helm", 0) | ("helm", 1) => 1,
            _ => 0,
        };
        let cutout = images[im].rgba.chunks_exact(4).any(|rgba| rgba[3] == 0);
        let matname = format!("HZ_{gender}_{part}_{id}_{i}");
        strips.insert(mats.len() as u32, indices);
        mats.push(mrl::Material {
            name: matname,
            albedo: im,
            cutout,
        });
    }
    mesh.strips = strips;
    for (i, im) in images.iter().enumerate() {
        let path = format!("{name}_BM{i}");
        let data = tex::rgba8(im.width, im.height, &im.rgba)?;
        paths.push(path.clone());
        assets.push(Asset {
            name: path,
            kind: arc::TEXTURE,
            data,
        });
    }
    let im = &images[0];
    let mut spec = im.rgba.clone();
    for p in spec.chunks_exact_mut(4) {
        let low = *p[..3].iter().min().unwrap();
        let light = if p[3] == 0 { 0 } else { low / 2 + 10 };
        p.copy_from_slice(&[light, light, light, 255]);
    }
    let specpath = format!("{name}_S");
    paths.push(specpath.clone());
    assets.push(Asset {
        name: specpath,
        kind: arc::TEXTURE,
        data: tex::rgba8(im.width, im.height, &spec)?,
    });
    let names = mats.iter().map(|m| m.name.clone()).collect::<Vec<_>>();
    let mut mr = mrl::encode(&template, &paths, &mats, paths.len() - 1)?;
    mrl::show_backfaces(&mut mr)?;
    let mut mo = model::encode_with_ids(&bones, &[mesh], &names, &ids)?;
    let start = read32(&mo, 36) as usize;
    for (i, mirror) in mirrors.iter().enumerate() {
        mo[start + 24 * i + 2] = *mirror;
    }
    assets.push(Asset {
        name: name.clone(),
        kind: arc::MATERIAL,
        data: mr,
    });
    assets.push(Asset {
        name,
        kind: arc::MODEL,
        data: mo,
    });
    let archive = arc::encode(&assets)?;
    for (e, asset) in arc::entries(&archive)?.iter().zip(&assets) {
        ensure!(e.name == asset.name && e.kind == asset.kind && e.unpack()? == asset.data);
    }
    fs::write(dir.join(format!("{part}.arc")), archive)?;
    Ok(())
}
