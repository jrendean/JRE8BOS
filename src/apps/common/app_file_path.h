#ifndef APP_FILE_PATH_H
#define APP_FILE_PATH_H
/* App-linked exact-file policy atop OS lexical normalization. Reject empty,
 * wildcard and oversized leaves; preserve an absolute root when splitting.
 * Inputs and output buffers must not alias. No directory iterator is opened. */
unsigned char app_file_path_split(const char* path,char* directory,unsigned int directory_max,
                                  char* filename,unsigned int filename_max);
#endif
