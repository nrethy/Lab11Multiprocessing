// 
//  mandel.c
//  Based on example code found here:
//  https://users.cs.fiu.edu/~cpoellab/teaching/cop4610_fall22/project3.html
//
//  Converted to use jpg instead of BMP and other minor changes
//  
///
#include <stdlib.h>
#include <stdio.h>
#include <unistd.h>
#include "jpegrw.h"
#include <pthread.h>

// local routines
static int iteration_to_color( int i, int max );
static int iterations_at_point( double x, double y, int max );
static void compute_image(imgRawImage *img, double xmin, double xmax, double ymin, double ymax, int max, int threadcount);
static void show_help();

int main( int argc, char *argv[] )
{
	char c;

	// These are the default configuration values used
	// if no command line arguments are given.
	const char *outfile = "mandel.jpg";
	double xcenter = 0;
	double ycenter = 0;
	double xscale = 4;
	double yscale = 0; // calc later
	int    image_width = 1000;
	int    image_height = 1000;
	int    max = 1000;
        int    threadcount = 1;
	// For each command line argument given,
	// override the appropriate configuration value.

	while((c = getopt(argc,argv,"x:y:s:W:H:m:o:h:t:"))!=-1) {
		switch(c) 
		{
			case 'x':
				xcenter = atof(optarg);
				break;
			case 'y':
				ycenter = atof(optarg);
				break;
			case 's':
				xscale = atof(optarg);
				break;
			case 'W':
				image_width = atoi(optarg);
				break;
			case 'H':
				image_height = atoi(optarg);
				break;
			case 'm':
				max = atoi(optarg);
				break;
			case 'o':
				outfile = optarg;
				break;
			case 'h':
				show_help();
				exit(1);
				break;
                        case 't':
                                threadcount = atoi(optarg);
                                break;

		}
	}

	// Calculate y scale based on x scale (settable) and image sizes in X and Y (settable)
	yscale = xscale / image_width * image_height;

	// Display the configuration of the image.
	printf("mandel: x=%lf y=%lf xscale=%lf yscale=%1f max=%d outfile=%s\n",xcenter,ycenter,xscale,yscale,max,outfile);

	// Create a raw image of the appropriate size.
	imgRawImage* img = initRawImage(image_width,image_height);

	// Fill it with a black
	setImageCOLOR(img,0);

	// Compute the Mandelbrot image
	compute_image(img,xcenter-xscale/2,xcenter+xscale/2,ycenter-yscale/2,ycenter+yscale/2,max, threadcount);

	// Save the image in the stated file.
	storeJpegImageFile(img,outfile);

	// free the mallocs
	freeRawImage(img);

	return 0;
}




/*
Return the number of iterations at point x, y
in the Mandelbrot space, up to a maximum of max.
*/

int iterations_at_point( double x, double y, int max )
{
	double x0 = x;
	double y0 = y;

	int iter = 0;

	while( (x*x + y*y <= 4) && iter < max ) {

		double xt = x*x - y*y + x0;
		double yt = 2*x*y + y0;

		x = xt;
		y = yt;

		iter++;
	}

	return iter;
}
// struct for passing information to color_pixel
struct color_data{
    int xstart;
    int xend;
    imgRawImage* img;
    double xmin, xmax, ymin, ymax;
    int max;
};


/*
helper method to color one pixel in the mandelbrot set
*/
void *color_pixel(void *info){
    struct color_data *data = (struct color_data *)info;    
    int height = data->img->height;
    int width = data->img->width;
    for(int j=0;j<height;j++) {
        for(int i = data->xstart; i<data->xend; i++) {
        // Determine the point in x,y space for that pixel.
        double x = data->xmin + i *(data->xmax-data->xmin)/width;
        double y = data->ymin + j*(data->ymax-data->ymin)/height;
        // Compute the iterations at that point.
        int iters = iterations_at_point(x,y,data->max);
        // Set the pixel in the bitmap.
        setPixelCOLOR(data->img,i,j,iteration_to_color(iters,data->max));
        }
    }
    return 0;
}

/*
Compute an entire Mandelbrot image, writing each point to the given bitmap.
Scale the image to the range (xmin-xmax,ymin-ymax), limiting iterations to "max"
*/

void compute_image(imgRawImage* img, double xmin, double xmax, double ymin, double ymax, int max, int threadcount){
    int width = img->width;
    // making threads;
    pthread_t *threads = malloc(threadcount*sizeof(pthread_t));
    // making information for each slice of the image
    struct color_data *info = malloc(threadcount * sizeof(struct color_data));
    int slice = width/threadcount;
    for(int i=0; i<threadcount; i++){
        // filling each struct with information for the slice
        info[i].xstart = i * slice;
        if(i == threadcount - 1){
            info[i].xend = width;
        }else{
            info[i].xend = (i + 1) * slice;
        }
        info[i].img  = img;
        info[i].xmin = xmin; 
        info[i].xmax = xmax;
        info[i].ymin = ymin;
        info[i].ymax = ymax;
        info[i].max  = max;
        // sending thread to color_pixel with the struct for its part
        pthread_create(&threads[i], NULL, color_pixel, &info[i]);
    }
    // wait for threads
    for(int i=0; i<threadcount; i++){
        pthread_join(threads[i], NULL);
    }
    // free memory
    free(threads);
    free(info);
}


/*
Convert a iteration number to a color.
Here, we just scale to gray with a maximum of imax.
Modify this function to make more interesting colors.
*/
int iteration_to_color( int iters, int max )
{
	int color = 0xFFFFFF*iters/(double)max;
	return color;
}


// Show help message
void show_help()
{
	printf("Use: mandel [options]\n");
	printf("Where options are:\n");
	printf("-m <max>    The maximum number of iterations per point. (default=1000)\n");
	printf("-x <coord>  X coordinate of image center point. (default=0)\n");
	printf("-y <coord>  Y coordinate of image center point. (default=0)\n");
	printf("-s <scale>  Scale of the image in Mandlebrot coordinates (X-axis). (default=4)\n");
	printf("-W <pixels> Width of the image in pixels. (default=1000)\n");
	printf("-H <pixels> Height of the image in pixels. (default=1000)\n");
	printf("-o <file>   Set output file. (default=mandel.bmp)\n");
	printf("-h          Show this help text.\n");
        printf("-t <threads> Specify the number of threads\n");
	printf("\nSome examples are:\n");
	printf("mandel -x -0.5 -y -0.5 -s 0.2\n");
	printf("mandel -x -.38 -y -.665 -s .05 -m 100\n");
	printf("mandel -x 0.286932 -y 0.014287 -s .0005 -m 1000\n\n");
}
