//! Build-specific addresses the cloth callbacks read (1.1.1 `e0f3ccfa` and 1.1.3 `b2881798`).

use std::sync::OnceLock;

/// The bending pass: `cloth.bend`'s function, run whole from its callback (check mode, and the rest of a call done in
/// part).
pub(crate) const BEND_FN: u64 = 0x81c7_f880;
/// The skinned-anchor pass: `cloth.anchor`'s (check mode).
pub(crate) const ANCHOR_FN: u64 = 0x81c7_bd00;
/// Prepare Matrices: `cloth.matrices`' (check mode).
pub(crate) const PM_FN: u64 = 0x81cd_ff40;
/// The solver's constants: a pointer the game keeps (`[+0x50]`, `[+0x60]`, `[+0x160]`, `[+0x250]` read at run time).
pub(crate) const TABLE_PTR: u64 = 0x84ca_4680;
/// The image's 16-byte lane mask the capsule's and the sphere's contact dispatch read.
pub(crate) const CAP_MASK_CONST: u64 = 0x83e4_0bc0;
/// The image's four 15-entry u16 jump tables of the capsule's mode 0 (0x78 bytes).
pub(crate) const CAP_TABLES: u64 = 0x83eb_8814;
/// The image's four 15-entry u16 jump tables of the sphere's mode 0 (0x78 bytes).
pub(crate) const SPH_TABLES: u64 = 0x83eb_9624;

// OoT 1.1.3 (build b2881798) verified addresses:
const BEND_FN_113: u64 = 0x81c5_4980;
const ANCHOR_FN_113: u64 = 0x81c5_0e00;
const PM_FN_113: u64 = 0x81cb_5040;
const TABLE_PTR_113: u64 = 0x84c8_57d8;
const CAP_MASK_CONST_113: u64 = 0x83e2_1d70;
const CAP_TABLES_113: u64 = 0x83e9_99f4;
const SPH_TABLES_113: u64 = 0x83e9_a804;

#[inline]
fn is_113() -> bool {
    static IS_113: OnceLock<bool> = OnceLock::new();
    *IS_113.get_or_init(|| host_sys::info::build_id().starts_with("b2881798"))
}

#[inline]
pub(crate) fn bend_fn() -> u64 { if is_113() { BEND_FN_113 } else { BEND_FN } }
#[inline]
pub(crate) fn anchor_fn() -> u64 { if is_113() { ANCHOR_FN_113 } else { ANCHOR_FN } }
#[inline]
pub(crate) fn pm_fn() -> u64 { if is_113() { PM_FN_113 } else { PM_FN } }
#[inline]
pub(crate) fn table_ptr() -> u64 { if is_113() { TABLE_PTR_113 } else { TABLE_PTR } }
#[inline]
pub(crate) fn cap_mask_const() -> u64 { if is_113() { CAP_MASK_CONST_113 } else { CAP_MASK_CONST } }
#[inline]
pub(crate) fn cap_tables() -> u64 { if is_113() { CAP_TABLES_113 } else { CAP_TABLES } }
#[inline]
pub(crate) fn sph_tables() -> u64 { if is_113() { SPH_TABLES_113 } else { SPH_TABLES } }
