#ifndef KUTILITY_CONVOLUTION_DEFAULT_TCC
#define KUTILITY_CONVOLUTION_DEFAULT_TCC

namespace kutility
{

/// do not call directly. use through conv_horizontal and conv_vertical
   template<class T1, class T2> inline
   void conv_buffer_(T1* buffer, T2* kernel, int rsize, int ksize)
   {
      // 16 outputs at a time, each with its own sum in the original tap order,
      // so the sums are independent and can be computed in vector registers.
      // outputs are stored after the block: later blocks only read buffer[i+16..].
      int i=0;
      for( ; i+16<=rsize; i+=16 )
      {
         float sum[16] = {0};
         for( int j=0; j<ksize; j++ )
         {
            for( int t=0; t<16; t++ )
               sum[t] += buffer[i+j+t] * kernel[j];
         }
         for( int t=0; t<16; t++ )
            buffer[i+t]=sum[t];
      }
      for( ; i<rsize; i++ )
      {
         float sum = 0;
         for( int j=0; j<ksize; j++ )
         {
            sum += buffer[i+j] * kernel[j];
         }
         buffer[i]=sum;
      }
   }

   /// rows are read from src and the result is written to image; src may be image.
   template<class T1, class T2> inline
   void conv_horizontal(const T1* src, T1* image, int h, int w, T2 *kernel, int ksize)
   {
      int halfsize = ksize / 2;
      assert(w + ksize < 4096);

      T1  buffer[4096];
      for( int r=0; r<h; r++)
      {
         int rw = r*w;

         for( int i=0; i<halfsize; i++)
            buffer[i] = src[rw];

         memcpy( &(buffer[halfsize]), &(src[rw]), w*sizeof(T1) );

         T1 temp = src[rw+w-1];
         for( int i=0; i<halfsize; i++)
            buffer[i+halfsize+w] = temp;

         conv_buffer_(buffer, kernel, w, ksize);

         for( int c=0; c<w; c++)
            image[rw+c] = buffer[c];
      }
   }

   template<class T1, class T2> inline
   void conv_horizontal(T1* image, int h, int w, T2 *kernel, int ksize)
   {
      conv_horizontal( (const T1*)image, image, h, w, kernel, ksize );
   }

   template<class T1, class T2> inline
   void conv_vertical(T1* image, int h, int w, T2 *kernel, int ksize)
   {
      T1  buffer[4096];

      int halfsize = ksize / 2;
      assert(h + ksize < 4096);

      int h_1w = (h-1)*w;

      // full strips of 16 columns: the strip is copied row by row into a padded
      // buffer so each output row is computed from contiguous loads instead of
      // a strided gather per column. every pixel keeps its sum in the original
      // tap order. leftover columns go through the per-column loop below.
      const int S = 16;
      int c=0;
      if( w >= S )
      {
         T1* strip = new T1[(h+2*halfsize)*S];
         for( ; c+S<=w; c+=S )
         {
            for( int i=0; i<halfsize; i++ )
               memcpy( strip+i*S, image+c, S*sizeof(T1) );
            for( int i=0; i<h; i++ )
               memcpy( strip+(halfsize+i)*S, image+i*w+c, S*sizeof(T1) );
            for( int i=0; i<halfsize; i++ )
               memcpy( strip+(halfsize+h+i)*S, image+h_1w+c, S*sizeof(T1) );

            for( int r=0; r<h; r++ )
            {
               float sum[S] = {0};
               for( int j=0; j<ksize; j++ )
               {
                  for( int t=0; t<S; t++ )
                     sum[t] += strip[(r+j)*S+t] * kernel[j];
               }
               for( int t=0; t<S; t++ )
                  image[r*w+c+t] = sum[t];
            }
         }
         delete []strip;
      }

      for( ; c<w; c++)
      {
         for(int i=0; i<halfsize; i++)
            buffer[i] = image[c];

         for( int i=0; i<h; i++)
            buffer[halfsize+i] = image[i*w+c];

         for( int i=0; i<halfsize; i++)
            buffer[halfsize+i+h] = image[h_1w+c];

         conv_buffer_(buffer, kernel, h, ksize);

         for(int r=0; r<h; r++ )
         {
            image[r*w+c] = buffer[r];
         }
      }
   }

   template<typename T> inline
   void convolve_sym_( T* image, int h, int w, T* kernel, int ksize )
   {
      conv_horizontal( image, h, w, kernel, ksize );
      conv_vertical  ( image, h, w, kernel, ksize );
   }

   /// convolves src into dst; the horizontal pass reads src directly so no copy is made
   template<typename T> inline
   void convolve_sym_( const T* src, T* dst, int h, int w, T* kernel, int ksize )
   {
      conv_horizontal( src, dst, h, w, kernel, ksize );
      conv_vertical  ( dst, h, w, kernel, ksize );
   }
}

#endif
