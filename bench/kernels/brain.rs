#[no_mangle]
pub unsafe extern "C" fn fair_brain(genes: *const f32, glen: usize, input: *const f32,
    ilen: usize, out: *mut f32, olen: usize, n: usize) {
    if n > glen / 192 || n > ilen / 24 || n > olen / 8 { return; }
    let genes = std::slice::from_raw_parts(genes, glen);
    let input = std::slice::from_raw_parts(input, ilen);
    let out = std::slice::from_raw_parts_mut(out, olen);
    for i in 0..n {
        for row in 0..8 {
            let mut sum = 0.0f32;
            for j in 0..24 {
                sum += genes[i*192 + row*24 + j] * input[i*24 + j];
            }
            out[i*8 + row] = sum / (1.0 + sum.abs());
        }
    }
}
