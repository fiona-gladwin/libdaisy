#ifndef KUTILITY_CONVOLUTION_H
#define KUTILITY_CONVOLUTION_H

#if defined(WITH_OPENCV) && defined(WITH_OPENCV_EXTRAS)
   #include "kutility/convolution_opencv.h"
#else
   #include "kutility/convolution_default.h"
#endif

namespace kutility
{
   inline void convolve_sym( float* image, int h, int w, float* kernel, int ksize, float* out=NULL )
   {
      if( out == NULL ) out = image;
      convolve_sym_(image, out, h, w, kernel, ksize);
   }
   inline void convolve_sym( double* image, int h, int w, double* kernel, int ksize, double* out=NULL )
   {
      if( out == NULL ) out = image;
      convolve_sym_(image, out, h, w, kernel, ksize);
   }
}
#endif
