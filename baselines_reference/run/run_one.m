function run_one(alg, in_png, out_png, set_name)
% Demosaick one reference image with the original authors' MATLAB code.
% The GRBG mosaic is formed inside each package. Dataset-specific settings
% follow the authors' notes: RI/MLRI sigma = 1e8 for Kodak, 1 for IMAX/McMaster.
  pkg load image
  here = fileparts(mfilename("fullpath"));
  rgb = double(imread(in_png));
  kodak = strcmp(set_name, "kodak24");
  switch alg
    case "MSG"
      addpath(fullfile(here, "..", "MSG_Matlab_Code"));
      out = MSG_Bayer(rgb);
    case "GBTF"
      addpath(fullfile(here, "..", "GBTF", "GBTF_Matlab_Code"));
      out = GBTFdemosaic(CFA_bayer(rgb));
    case "RI"
      addpath(fullfile(here, "..", "official", "ICIP2013_RI_code"));
      out = demosaick(rgb, "grbg", ifelse_(kodak, 1e8, 1));
    case "MLRI"
      addpath(fullfile(here, "..", "official", "EI2014_MLRI_code"));
      out = demosaick(rgb, "grbg", ifelse_(kodak, 1e8, 1));
    case "ARI"
      addpath(fullfile(here, "..", "official", "ICIP2015_ARI_code_octave"));
      out = demosaick(rgb, "grbg");
    otherwise
      error("unknown algorithm %s", alg);
  end
  imwrite(uint8(round(min(max(out, 0), 255))), out_png);
end

function v = ifelse_(c, a, b)
  if c, v = a; else, v = b; end
end
