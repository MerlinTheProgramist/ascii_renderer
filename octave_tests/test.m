clear all;

pkg load image;


global CHARS;
global CHARACTERS;
global CELL_H;
global CELL_W;
CHARS = [' ', '.', ':', '-', '=', '+', '*', '#', '%', '@'];
CELL_H = 24;
CELL_W = 14;
CHARACTERS = {};

function r = radius(k,n,b)
    if k>n-b
        r = 1;            % put on the boundary
    else
        r = sqrt(k-1/2)/sqrt(n-(b+1)/2);     % apply square root
    end
end

function [ps] = sunflower(n, rad, alpha)   %  example: n=500, alpha=2
    ps = zeros(n,2);
    b = round(alpha*sqrt(n));      % number of boundary points
    phi = (sqrt(5)+1)/2;           % golden ratio
    for k=1:n
        r = radius(k,n,b)*rad;
        theta = 2*pi*k/phi^2;
        ps(k, :) = floor([r*cos(theta), r*sin(theta)]);
    end
end

% n -> number of samples per circle (3 for image, 500 for letter)
function pos = im_qualify(im, n)
  [H,W] = size(im);

  OFFSET = 0.15;
  rad = 0.85*W/3;

  if(n<=4)
    samples_pattern = rad*4/9*[sin((1:n)*2*pi/n); cos((1:n)*2*pi/n)]';
  else
    samples_pattern = sunflower(n, rad, 1);
  endif


  %clf;
  %hold on;
  %imshow(im);

  pos = zeros(2,3);

  for i=1:2
    x = rad+ (W-2*rad) * (i-1);
    for j=1:3
      y = rad + (j-1)*(H-(2-OFFSET)*rad)/2 - (i-1)*rad*OFFSET;

      samples = round([y,x]+samples_pattern);
      samples = samples(0 < samples(:,1) & samples(:,1) < H & 0<samples(:,2) & samples(:,2)<W, :);
      ind = sub2ind(size(im), samples(:,1), samples(:,2));
      pos(i,j) = mean(im(ind));

      %if(n<100)
        %t = linspace(0,2*pi,20)';
        %patch(x+rad*sin(t), y + rad*cos(t), pos(i,j)*[1,1,1], 'facealpha', 0.5)
        %viscircles([samples(:,2),samples(:,1)], ones(1,size(samples, 1)))
      %endif

    endfor
  endfor

  pos = [pos(1,:), pos(2,:)];
  %if(n<100)
  %  %pause;
  %endif
  hold off;

endfunction

function vec = enchance_contrast(vec, exponent)
  max_val = max(vec);
  vec = vec/max_val;
  vec = vec.^exponent;
  vec = vec*max_val;
endfunction

function pos = char_qualify(c)
    global CELL_H;
    global CELL_W;
    PT = 400;
    SF = 0.67;

    letter = zeros(floor(PT*SF*CELL_H/CELL_W), floor(PT*SF));
    mid = floor(size(letter)/2);

    letter = insertText(letter, flip(mid), c, 'FontSize', PT, 'TextColor', 'white' ,'BoxOpacity', 0, 'AnchorPoint', 'Center','Font', 'monospace');
    letter=rgb2gray(letter);
    %letter(mid(1), mid(2), :) = 1;

    pos = im_qualify(letter, 500);

    pos = enchance_contrast(pos, 2);

    printf("'%c' =",c); disp(pos);
    %if(c == '@')
    %  pause;
    %endif

    %rad = mid(1)/2*0.95;
    %sample_pattern = sunflower(500, rad, 1);

    %bottom_pos = [mid,0.5*mid] + sample_pattern;
    %top_pos = [mid,1.5*mid] + sample_pattern;

    %i_bottom = sub2ind(size(letter), bottom_pos(:, 2), bottom_pos(:, 1));
    %i_top = sub2ind(size(letter), top_pos(:, 2), top_pos(:, 1));

    %imshow(letter);
    %viscircles([mid, 0.5*mid; mid,1.5*mid],[rad, rad]);
    %viscircles([bottom_pos; top_pos], ones(1,1000));

    %bottom = mean(letter(i_bottom));
    %top = mean(letter(i_top));

    % plot(points(:, 1), points(:, 2), 'o');
    % axis equal
endfunction

function best_char = find_best_character(vec)
  global CHARACTERS;
  best_char = '';
  best_dist = inf;

  for C=CHARACTERS
    C=C{1,1};
    [pos, c] = C{:};
    if norm(pos-vec) < best_dist
      best_dist = norm(pos-vec);
      best_char = c;
    endif
  endfor
end

function [lum] = rgb_to_luminance (r,g,b)
  lum = 0.2126*r + 0.7152*g + 0.0722*b;
end


function [c] = character_from_lightness(lightness)
  global CHARS;
  index = floor(lightness * (length(CHARS)-1));
  c = CHARS(1+index);
end

%char_qualify('T');
%hold on;
%n = 3;
%s = 20/2*[cos((1:n)*2*pi/n); sin((1:n)*2*pi/n)]'
%viscircles([0,0], [20]);
%plot(s(:,1), s(:,2), 'ro');

%im = ones(CELL_H, CELL_W)*0.5;
%im(3:8,4:12) = 1;
%im_qualify(im, 3);
%return


% quantify each ASCII character
hold on;
for i=32:126
  c = char(i);
  pos = char_qualify(c);
  CHARACTERS{end+1} = {pos,c};
  %plot(t,b, 'rx');
  %text(t,b, c,'VerticalAlignment','bottom', 'HorizontalAlignment','right', 'FontSize', 15)
end
printf("ASCII qualification DONE!\n");


[A,map,alpha] = imread("input/circle.png");
I = ind2rgb(A, map);
I = rgb2gray(I);

W = size(I, 1);
H = size(I, 2);

CELLS_H = floor(H/CELL_H);
CELLS_W = floor(W/CELL_W);

I = I(1:CELLS_W*CELL_W, 1:CELLS_H*CELL_H, :);

CHAR_RATIO = CELL_H / CELL_W;
OUT_CHAR_SIZE = 40;
out = ones(OUT_CHAR_SIZE*CELLS_W, round(OUT_CHAR_SIZE*CELLS_H*CHAR_RATIO), 3);

printf("Image preprocessing DONE!\n");
%clf;
%hold on;
%imshow(I);

for y=1:CELL_H:(CELLS_H-1)*CELL_H
  line = "";
  for x=1:CELL_W:(CELLS_W-1)*CELL_W
    cell = I(y:y+CELL_H, x:x+CELL_W); % , :)
    %cell = rgb2gray(cell);
    pos = im_qualify(cell,3);
    c = find_best_character(pos);

    %out = insertText(out, round([x/CELL_W*OUT_CHAR_SIZE + OUT_CHAR_SIZE/2, y/CELL_H*OUT_CHAR_SIZE*CHAR_RATIO + OUT_CHAR_SIZE*CHAR_RATIO/2]), c, 'Font', 'monospace', 'TextBoxColor', [1,1,1], 'BoxOpacity', 0, 'FontSize', OUT_CHAR_SIZE, 'AnchorPoint', 'Center');

    %rectangle("Position", [x,y,CELL_W,CELL_H], 'EdgeColor', 'red');
    %I = insertText(I, [x+CELL_W/2,y+CELL_H/2],  c, 'TextColor', 'red','fontsize', CELL_H,'BoxOpacity', 0, 'AnchorPoint', 'Center');
    #text(x+CELL_W/2,y+CELL_H/2, c, 'Color', 'red','horizontalalignment', 'center', 'fontsize', )

    %avg = mean(cell, [1,2]);
    %lum = rgb_to_luminance(avg(1), avg(2), avg(3));
    %c = character_from_lightness(lum);


    %if(c==' ')
    %  line = [line, '.'];
    %else
      line = [line, c];
    %endif
  end
  out_y = 1+(y-1)/CELL_H*OUT_CHAR_SIZE*CHAR_RATIO;
  out = insertText(out, [0, out_y], line, 'Font', 'Monocraft', 'TextBoxColor', [1,1,1], 'BoxOpacity', 0, 'FontSize', OUT_CHAR_SIZE);
  printf("%s\n",line);
end
%imshow(I);
imshow(out*0.5+0.5*imresize(I, size(out,[1,2])));

