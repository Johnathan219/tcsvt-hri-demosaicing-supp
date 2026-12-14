function run_alg(alg, set_name)
% Demosaick every reference PNG of data/<set_name> with the original authors' MATLAB code.
% The GRBG mosaic is formed inside each package. Dataset settings follow the authors'
% notes: RI/MLRI sigma = 1e8 for Kodak, 1 for IMAX/McMaster.
  here = fileparts(mfilename('fullpath'));
  root = fullfile(here, '..');
  switch alg
    case 'MSG',  addpath(fullfile(root, 'official', 'MSG_matlab'));
    case 'GBTF', addpath(fullfile(root, 'GBTF', 'GBTF_Matlab_Code'));
    case 'RI',   addpath(fullfile(root, 'official', 'ICIP2013_RI_code'));
    case 'MLRI', addpath(fullfile(root, 'official', 'EI2014_MLRI_code'));
    case 'ARI',  addpath(fullfile(root, 'official', 'ICIP2015_ARI_code'));
    otherwise,   error('unknown algorithm %s', alg);
  end
  if strcmp(set_name, 'kodak24'), sigma = 1e8; else, sigma = 1; end
  out_dir = fullfile(root, 'results_matlab', alg, set_name);
  if ~exist(out_dir, 'dir'), mkdir(out_dir); end
  files = dir(fullfile(root, 'data', set_name, '*.png'));
  for k = 1:numel(files)
    rgb = double(imread(fullfile(files(k).folder, files(k).name)));
    switch alg
      case 'MSG',  out = MSG_Bayer(rgb);
      case 'GBTF', out = GBTFdemosaic(CFA_bayer(rgb));
      case {'RI', 'MLRI'}, out = demosaick(rgb, 'grbg', sigma);
      case 'ARI',  out = demosaick(rgb, 'grbg');
    end
    imwrite(uint8(round(min(max(real(out), 0), 255))), fullfile(out_dir, files(k).name));
  end
  fprintf('%s %s: %d images\n', alg, set_name, numel(files));
end
