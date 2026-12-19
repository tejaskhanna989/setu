use super::*;

#[test]
fn every_case_is_recorded() {
    let table = recorded().unwrap();
    let cases = corpus::all();
    assert_eq!(table.len(), cases.len());
    for case in &cases {
        assert!(table.contains_key(case.name.as_str()), "{}", case.name);
    }
}

/// The regression check: every case through Setu gives the outcome
/// recorded on the Mac, except the known differences, which still differ.
/// Setu runs the cases in exact guest mappings, which only an x86-64 Linux
/// or macOS host has.
#[test]
#[cfg(all(target_arch = "x86_64", any(target_os = "linux", target_os = "macos")))]
fn setu_matches_the_recorded_mac() {
    let table = recorded().unwrap();
    let cases = corpus::all();
    let endings = setu::run(&cases).unwrap();
    let mut unexpected = Vec::new();
    for (case, ending) in cases.iter().zip(&endings) {
        let setu = record::outcome(case, ending);
        let mac = table[case.name.as_str()];
        match known_difference(&case.name) {
            None if setu != mac => {
                unexpected.push(format!("{}: mac {mac}, setu {setu}", case.name))
            }
            Some(_) if setu == mac => unexpected.push(format!("{}: no longer differs", case.name)),
            _ => {}
        }
    }
    assert!(unexpected.is_empty(), "{}", unexpected.join("\n"));
}
