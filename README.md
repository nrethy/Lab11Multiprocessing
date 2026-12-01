# Lab 11: Multiprocessing
## Purpose:
  Demonstrate multiprocessing by using child processes to generate images of the mandelbrot set, and then create a video with these images in ffmpeg
## Implementation:
 My implementation uses getopt to parse the input for the number of children. Upon getting the children count, it will loop for the number of frames, making sure that the number of children is less than the number of remaining frames. If the number of remaining frames is less than the number of children, it will decrease our number of children to the remaining number of frames. It will then fork for our number of children, having each child make a new image with a different scale and filename corresponding to its value i, as well as the current frame count. The code then waits for each child to be done, and then decrements frames for the number of children. It will then use ffmpeg to generate an mp4 using our mandel images, and then, as an added quality-of-life feature, it will delete all the mandel images, leaving just the video.
## Results
![Graphed Results](graph.jpg)
## Discussion of Results
  We can see a sizeable improvement with the first 3 data points, although we do begin to see diminishing marginal returns after 10 processes, as our runtimes between 10 and 20 are pretty close to each other. I believe this is likely because we have 14 processors on these computers, which means that after 14 processes the computers will begin to need to share cores to continue doing processes.
## Multithreaded Implementation:
  To implement multi threading, compute_image was largely reworked. Compute_image now takes an additional parameter for a number of threads. When running, compute_image creates a pointer which stores our specified number of threads, as well as an additional pointer which stores structs that contain the information needed to calculate the images of the mandelbrot set. A loop is then ran which will fill each struct with the information needed to calculate its section, and then send a thread off to make the section with the struct. The thread is sent off to the color_pixel function, which will run largely the same code as the original compute_image, except it only computes a smaller part of the image, and also takes information from our struct. Compute_image will then wait for the image to be fully generated, and then free our pointers for our threads and structs.
## Results
![Graphed Results](graph2.jpg)
## Discussion of Results
