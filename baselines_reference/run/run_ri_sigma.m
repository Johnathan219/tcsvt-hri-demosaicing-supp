function run_ri_sigma(alg, sigma, tag)
% Rerun RI or MLRI (authors' code) on Kodak24 with an explicit sigma, output to results_matlab/<alg>_<tag>/kodak24.
  alg = char(alg); tag = char(tag);
  here = fileparts(mfilename('fullpath')); root = fullfile(here, '..');
  switch alg
    case 'RI',   addpath(fullfile(root, 'official', 'ICIP2013_RI_code'));
    case 'MLRI', addpath(fullfile(root, 'official', 'EI2014_MLRI_code'));
  end
  out_dir = fullfile(root, 'results_matlab', [alg '_' tag], 'kodak24'); if ~exist(out_dir, 'dir'), mkdir(out_dir); end
  files = dir(fullfile(root, 'data', 'kodak24', '*.png'));
  for k = 1:numel(files)
    rgb = double(imread(fullfile(files(k).folder, files(k).name)));
    out = demosaick(rgb, 'grbg', sigma);
    imwrite(uint8(round(min(max(real(out), 0), 255))), fullfile(out_dir, files(k).name));
  end
end
