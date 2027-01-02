// Export the selected Frontier armor. Pass all paths explicitly so that the
// input data directories are only used for reading.
mod armor;
use anyhow::{Context, Result, ensure};
use mhfz_resource::pac;
use std::{env, fs, path::PathBuf};

fn main() -> Result<()> {
    let dirs: Vec<_> = env::args_os().skip(1).map(PathBuf::from).collect();
    ensure!(
        dirs.len() == 3,
        "usage: harudo-source MHF_DAT GU_NATIVENX OUTPUT_NATIVENX"
    );
    let (dat, nx, dest) = (&dirs[0], &dirs[1], &dirs[2]);
    for gender in ["m", "f"] {
        for part in ["hair", "body", "arm", "wst", "leg"] {
            let archive = fs::read(dat.join(format!("extend/{gender}02_{part}.abn")))?;
            let slot = if part == "hair" { "helm" } else { part };
            for id in [2247, 2248] {
                let key = format!("{gender}_{part}{id}.bin");
                let block = pac::decode(pac::mha_member(&archive, &key)?.to_vec())?;
                armor::export(dat, nx, dest, gender, slot, id, &block).context(key.clone())?;
                println!("{key} -> {gender}/{id}/{slot}.arc");
            }
        }
    }
    Ok(())
}
