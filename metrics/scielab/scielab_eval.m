% S-CIELAB of the packaged output images (Zhang and Wandell implementation,
% protocol of Kiku et al.: 23 samples per degree, display data of the toolbox,
% 8-pixel crop). The toolbox is not redistributed; download scielab1-1-1 and set
% SCIELAB_DIR. Run from the package root:
%   SCIELAB_DIR=/path/to/scielab1-1-1 octave -q metrics/scielab/scielab_eval.m
% Prints one line per design and dataset and writes metrics/<design>/scielab_<dataset>.csv
root=pwd; sd=getenv('SCIELAB_DIR'); addpath(sd);
cd(sd); load displaySPD; load SmithPokornyCones; load displayGamma; cd(root);
sampPerDeg=23; rgb2lms=cones'*displaySPD; whitepoint=[1 1 1]*rgb2lms'; c=8;
d=dir(fullfile(root,'outputs')); d=d([d.isdir] & ~ismember({d.name},{'.','..'}));
sets={'kodak24','imax18'};
for k=1:numel(d)
  for s=1:2
    g=dir(fullfile(root,'ground_truth',sets{s},'*.png')); res=zeros(numel(g),1);
    fid=fopen(fullfile(root,'metrics',d(k).name,['scielab_' sets{s} '.csv']),'w'); fprintf(fid,'image,scielab\n');
    for i=1:numel(g)
      gt=double(imread(fullfile(root,'ground_truth',sets{s},g(i).name)));
      es=double(imread(fullfile(root,'outputs',d(k).name,sets{s},g(i).name)));
      [h,w,~]=size(gt); a=gt(c+1:h-c,c+1:w-c,:)/256; b=es(c+1:h-c,c+1:w-c,:)/256;
      l1=changeColorSpace(dac2rgb([a(:,:,1) a(:,:,2) a(:,:,3)],gammaTable),rgb2lms);
      l2=changeColorSpace(dac2rgb([b(:,:,1) b(:,:,2) b(:,:,3)],gammaTable),rgb2lms);
      e=scielab(sampPerDeg,l1,l2,whitepoint,'lms'); res(i)=mean(e(:));
      fprintf(fid,'%s,%.6f\n',g(i).name(1:end-4),res(i));
    end
    fclose(fid); printf('%-14s %-8s S-CIELAB %.4f\n',d(k).name,sets{s},mean(res)); fflush(stdout);
  end
end
