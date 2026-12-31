#include <pspiofilemgr.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <float.h>
#include "config.h"
#include "debug.h"
#include "kernelLibcEx.h"

//#define debuglog printf

#define BUFFER_SIZE 512
#define LINE_SIZE 128
static char buffer[BUFFER_SIZE];
#ifndef CONFIG_NOSAVE
static char ioScratch[BUFFER_SIZE];

static int appendSuffix(char* dst, size_t dstSize, const char* base, const char* suffix)
{
	size_t baseLen;
	size_t suffixLen;
	if (!dst || !base || !suffix) return -1;
	baseLen = strlen(base);
	suffixLen = strlen(suffix);
	if (baseLen >= dstSize || suffixLen >= dstSize - baseLen) return -1;
	memcpy(dst, base, baseLen);
	memcpy(dst + baseLen, suffix, suffixLen + 1);
	return 0;
}
#endif
static int bufferSize = 0;
static int bufferPos = 0;
static int readError = 0;

__attribute ((__noinline__)) static char* readLine( cfgFile* file )
{
	static char line[LINE_SIZE];
	int i = 0;
	int fpos = 0;
	int overflow = 0;
	if (readError) return 0;
	do
	{
		if (bufferSize==0)
		{
			bufferPos = 0;
			fpos = 0;
			file->fpos = sceIoLseek32( file->fd, 0, SEEK_CUR );
			if (file->fpos < 0) { readError = 1; return 0; }
			bufferSize = sceIoRead( file->fd, buffer, BUFFER_SIZE );
			if (bufferSize < 0) { bufferSize = 0; readError = 1; return 0; }
			if (bufferSize<=0)
			{
				file->fpos += fpos;
				if (!i && !overflow) return 0;
				line[overflow ? 0 : i] = 0;
				return line;
			}
		}
		while (bufferSize>0 && buffer[bufferPos]!='\n' && buffer[bufferPos]!='\r')
		{
			if (i<LINE_SIZE-1) line[i++] = buffer[bufferPos];
			else overflow = 1;
			bufferPos++;
			bufferSize--;
			fpos++;
		}
	}
	while (bufferSize==0);

	if (bufferSize>0 && buffer[bufferPos]=='\r')
	{
		bufferPos++;
		bufferSize--;
		fpos++;
	}
	if (bufferSize>0 && buffer[bufferPos]=='\n')
	{
		bufferPos++;
		bufferSize--;
		fpos++;
	}
	file->fpos += fpos;
	line[overflow ? 0 : i] = 0;
	return line;
}

static void fileSeek( cfgFile* file, int offs )
{
	debuglog("fileSeek: offs = %i, bufferPos = %i, bufferSize = %i\n", offs, bufferPos, bufferSize);
	if ((bufferPos + bufferSize > 0) && (file->fpos - bufferPos <= offs) && (file->fpos + bufferSize > offs))
	{
		bufferPos = offs - (file->fpos - bufferPos);
		bufferSize = (file->fpos + bufferSize) - offs;
		file->fpos = offs;
		if (sceIoLseek32( file->fd, offs+bufferSize, SEEK_SET ) < 0) readError = 1;
		debuglog("        : buffer rewind! bufferPos = %i, bufferSize = %i\n", bufferPos, bufferSize);
		return;
	}
	file->fpos = sceIoLseek32( file->fd, offs, SEEK_SET );
	if (file->fpos < 0) readError = 1;
	bufferPos = 0;
	bufferSize = 0;
}

#define NUM_CACHED_SECTIONS 2
static char last_section[NUM_CACHED_SECTIONS][64] = { { 0 } };
static int  last_section_offs[NUM_CACHED_SECTIONS] = { 0 };
static int	last_section_idx = 0;

static void resetReadState(void)
{
	readError = 0;
	bufferSize = 0;
	bufferPos = 0;
	memset(last_section, 0, sizeof(last_section));
	memset(last_section_offs, 0, sizeof(last_section_offs));
	last_section_idx = 0;
}

static int isSectionLine(const char* line)
{
	while (*line==' ' || *line=='\t') line++;
	return *line=='[';
}

static int sectionNameFits(const char* line)
{
	const char* end;
	while (*line==' ' || *line=='\t') line++;
	if (*line++!='[') return 0;
	end = strchr(line, ']');
	return end && end > line && end-line < 64;
}

static int elementNameFits(const char* line)
{
	const char* start;
	while (*line==' ' || *line=='\t') line++;
	start = line;
	while (*line && *line!=' ' && *line!='\t' && *line!='=') line++;
	return line > start && line-start < 64;
}

static int cfgElementFind( cfgFile* cfg, const char* name )
{
	if (cfg == 0) return 0;
	
	debuglog("cfgElementFind: name = '%s'\n", name);
	int i = 0;
	for (i=0;i<NUM_CACHED_SECTIONS;i++)
	{
		debuglog("              : last_section = '%s', last_section_offs = %i\n", last_section[i], last_section_offs[i]);
		if (strcasecmp( name, last_section[i] )==0)
		{
			debuglog("              : cached!'%s' [0x%X]\n", last_section[i], last_section_offs[i]);
			fileSeek( cfg, last_section_offs[i] );
			char* line = readLine( cfg );
			if (!line) return 0;
			debuglog("              : line = '%s'\n", line);
			return 1;
		}
	}
	
	fileSeek( cfg, 0 );
	int section_offs = cfg->fpos;
	char* line;
	while ((line=readLine( cfg ))!=0)
	{
		char section[64];
		if (sectionNameFits(line) && sscanf( line, "\\s[%63s]", section )==1)
		{
			if (strcasecmp( section, name )==0)
			{
				last_section_idx = (last_section_idx+1)%NUM_CACHED_SECTIONS;
				strcpy( last_section[last_section_idx], section );
				last_section_offs[last_section_idx] = section_offs;
				debuglog("              : '%s' [0x%X]\n", last_section[last_section_idx], last_section_offs[last_section_idx]);
				return 1;
			}
		}
		
		section_offs = cfg->fpos;
	}
	
	return 0;
}

cfgFile* cfgOpen( const char* filename )
{
	static cfgFile file;
	if (!filename || strlen(filename) >= sizeof(file.name)) return 0;
#ifndef CONFIG_NOSAVE
	if (strlen(filename) + 4 < sizeof(file.name)) {
		char backup[128];
		int probe = sceIoOpen(filename, PSP_O_RDONLY, 0);
		if (probe >= 0) sceIoClose(probe);
		else {
			if (appendSuffix(backup, sizeof(backup), filename, ".bak") < 0) return 0;
			probe = sceIoOpen(backup, PSP_O_RDONLY, 0);
			if (probe >= 0) {
				sceIoClose(probe);
				if (sceIoRename(backup, filename) < 0) return 0;
			}
		}
	}
#endif
	resetReadState();
	memset(&file,0,sizeof(file));
	
	file.fd = sceIoOpen( filename, PSP_O_RDWR | PSP_O_CREAT, 0777 );
	if (file.fd<0)
	{
		debuglog("Error opening config file '%s' (0x%08X).\n", filename, file.fd);
		return 0;
	}
	sceIoClose( file.fd );
	strcpy(file.name, filename);

	return &file;
}

void	cfgClose( cfgFile* cfg )
{
	if (cfg==0)
		return;
	
	sceIoClose( cfg->fd );
	cfg->fd = 0;
}

__attribute ((__noinline__)) const char*	cfgGetString( cfgFile* cfg, const char* section, const char* element, const char* default_value )
{
	if (!cfg)
		return default_value;
	
	if (!section || !element || *section==0 || *element==0)
		return default_value;
	
	debuglog("cfgGetString: '%s', '%s', '%s'\n", section, element, default_value);
	
	cfg->fd = sceIoOpen( cfg->name, PSP_O_RDWR | PSP_O_CREAT, 0777 );
	if (cfg->fd < 0) return default_value;
	resetReadState();
	if (!cfgElementFind( cfg, section ))
	{
		sceIoClose( cfg->fd );
		return default_value;
	}
	
	char* line;
	char name[64];
	static char value[128];
	int len = strlen(element)+1;
	while((line=readLine(cfg))!=0)
	{
		if (isSectionLine(line))
		{
			debuglog("            : end of section reached.\n");
			break;
		}
		
		line = strtok( line, ";#" );
		if (line && elementNameFits(line) && sscanf(line,"%63s\\*=%127s", name, value)==2)
		{
			debuglog("            : '%s' -> '%s'\n", name, value);
			if (strncasecmp( name, element, len )==0)
			{
				debuglog("            : match found.\n");
				sceIoClose( cfg->fd );
				return value;
			}
		}
	}
	debuglog("            : entry not found\n");
	sceIoClose( cfg->fd );
	return default_value;
}

const char* default_value_str = "0";

static int parseInteger(const char** input, int* result)
{
	const char* p = *input;
	unsigned int value = 0;
	unsigned int limit;
	int negative = 0;
	if (*p=='-' || *p=='+') negative = (*p++=='-');
	if (*p<'0' || *p>'9') return 0;
	limit = negative ? (unsigned int)INT_MAX + 1U : (unsigned int)INT_MAX;
	while (*p>='0' && *p<='9')
	{
		unsigned int digit = (unsigned int)(*p-'0');
		if (value > (limit-digit)/10U) return 0;
		value = value*10U + digit;
		p++;
	}
	*result = negative ? (value == (unsigned int)INT_MAX+1U ? INT_MIN : -(int)value) : (int)value;
	*input = p;
	return 1;
}

float	cfgGetFloat( cfgFile* cfg, const char* section, const char* element, float default_value )
{
	const char* ret = cfgGetString( cfg, section, element, default_value_str );
	const char* p;
	unsigned int mantissa = 0;
	int digits = 0, fraction = 0, hasDecimal = 0, exponent = 0, exponentDigits = 0, negativeExponent = 0;
	float value;
	debuglog("cfgGetFloat: '%s' (%p)\n", ret, ret);
	if (ret==default_value_str)
		return default_value;
	p = ret;
	if (*p=='+' || *p=='-') p++;
	while ((*p>='0' && *p<='9') || (*p=='.' && !hasDecimal)) {
		if (*p=='.') hasDecimal = 1;
		else {
			unsigned int digit = (unsigned int)(*p-'0');
			if (mantissa > ((unsigned int)INT_MAX-digit)/10U) return default_value;
			mantissa = mantissa*10U + digit;
			digits++;
			if (hasDecimal && ++fraction > 30) return default_value;
		}
		p++;
	}
	if (!digits) return default_value;
	if (*p=='e' || *p=='E') {
		p++;
		if (*p=='+' || *p=='-') negativeExponent = (*p++=='-');
		if (*p<'0' || *p>'9') return default_value;
		while (*p>='0' && *p<='9') {
			if (++exponentDigits > 3) return default_value;
			exponent = exponent*10 + (*p++-'0');
			if (exponent > 30) return default_value;
		}
	}
	if (*p || (negativeExponent ? -exponent : exponent)-fraction < -30) return default_value;
	value = __atof(&ret);
	if (value != value || value > FLT_MAX || value < -FLT_MAX) return default_value;
	return value;
}

int		cfgGetInt( cfgFile* cfg, const char* section, const char* element, int default_value )
{
	const char* ret = cfgGetString( cfg, section, element, default_value_str );
	if (ret==default_value_str)
		return default_value;
	while (*ret == ' ' || (*ret >= '\t' && *ret <= '\r'))
		ret++;
	int value;
	if (!parseInteger(&ret, &value)) return default_value;
	while (*ret == ' ' || (*ret >= '\t' && *ret <= '\r')) ret++;
	return *ret ? default_value : value;
}
/*
int		cfgGetFixed( cfgFile* cfg, const char* section, const char* element, int default_value, int base )
{
	char* ret = cfgGetString( cfg, section, element, default_value_str );
	if (ret==default_value_str)
		return default_value;
	
	int val, exp;
	__atof2( &ret, &val, &exp );
	if (exp==0)
	{
		return val*base;
	}
	int div = 10;
	int n = (exp>=0?exp:-exp);
	while (n--)
		div *= div;
	return (exp>=0?val*base*div:val*base/div);
}
*/

static	int	iretv[16];
/*
float*	cfgGetFloatv( cfgFile* cfg, const char* section, const char* element, float default_value[], int *sz )
{
	char* ret = cfgGetString( cfg, section, element, default_value_str );
	if (ret==default_value_str)
		return default_value;
	
	float* fretv = (float*)iretv;
	int i = 0;
	if (*ret=='<' || *ret=='(' || *ret=='[')
		ret++;
	while (*ret && *ret!='\n' && *ret!='>' && *ret!=')' && *ret!=']' && i++ < 16)
	{
		while (*ret==' ' || *ret=='\t')
			ret++;
		fretv[i-1] = __atof( &ret );
		int sep = 0;
		while ((*ret==' ' || *ret=='\t' || *ret==',' || *ret==';'))
		{
			if (*ret==',' || *ret==';')
			{
				if (sep) break; else sep = 1;
			}
			ret++;
		}
	}
	*sz = i;
	return fretv;
}
*/
int*	cfgGetIntv( cfgFile* cfg, const char* section, const char* element, int default_value[], int* sz )
{
	const char* ret = cfgGetString( cfg, section, element, default_value_str );
	debuglog("cfgGetIntv: '%s' (%p)\n", ret, ret);
	if (ret==default_value_str)
		return default_value;
	
	int i = 0;
	if (*ret=='<' || *ret=='(' || *ret=='[')
		ret++;
	while (*ret && *ret!='\n' && *ret!='>' && *ret!=')' && *ret!=']' && i < 16)
	{
		while (*ret==' ' || *ret=='\t')
			ret++;
		if (!parseInteger(&ret, &iretv[i])) return default_value;
		i++;
		debuglog("         : retv[%i] = '%i'\n", i-1, iretv[i-1]);
		int sep = 0;
		while (*ret==' ' || *ret=='\t' || *ret==',' || *ret==';')
		{
			if (*ret==',' || *ret==';')
			{
				if (sep) break; else sep = 1;
			}
			ret++;
		}
		if (*ret && *ret!='>' && *ret!=')' && *ret!=']' &&
			*ret!='+' && *ret!='-' && (*ret<'0' || *ret>'9')) return default_value;
	}
	if (sz)
		*sz = i;
	debuglog("         : sz = %i\n", i);
	return iretv;
}

#ifndef CONFIG_NOSAVE
static int lastSaveStep = 0;
static int lastSaveIoError = 0;

static void setSaveError(int step, int err)
{
	lastSaveStep = step;
	lastSaveIoError = err;
}

void cfgGetLastSaveError(int* step, int* err)
{
	if (step) *step = lastSaveStep;
	if (err) *err = lastSaveIoError;
}

static int checkAndClearStaleFile(const char* path, int protectNonEmpty)
{
	int fd = sceIoOpen(path, PSP_O_RDONLY, 0);
	if (fd < 0) return 0;
	if (protectNonEmpty) {
		int size = sceIoLseek32(fd, 0, SEEK_END);
		sceIoClose(fd);
		if (size != 0) return -1;
	} else {
		sceIoClose(fd);
	}
	return sceIoRemove(path);
}

static int trimWorkingFile(const char* name, int length)
{
	char trimmed[128];
	int source, destination, remaining = length, count, failed = 0;
	if (appendSuffix(trimmed, sizeof(trimmed), name, ".cut") < 0) return -1;
	source = sceIoOpen(name, PSP_O_RDONLY, 0);
	if (source < 0) return -1;
	destination = sceIoOpen(trimmed, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_EXCL, 0777);
	if (destination < 0) { sceIoClose(source); return -1; }
	while (remaining > 0) {
		count = sceIoRead(source, ioScratch, remaining < BUFFER_SIZE ? remaining : BUFFER_SIZE);
		if (count <= 0 || sceIoWrite(destination, ioScratch, count) != count) { failed = 1; break; }
		remaining -= count;
	}
	if (sceIoClose(source) < 0) failed = 1;
	if (sceIoClose(destination) < 0) failed = 1;
	if (!failed && sceIoRemove(name) >= 0 && sceIoRename(trimmed, name) >= 0) return 0;
	sceIoRemove(trimmed);
	return -1;
}

__attribute ((__noinline__)) static int cfgSetStringWorking( cfgFile* cfg, const char* section, const char* element, const char* value, int* changed )
{
	if (changed) *changed = 0;
	if (!cfg)
		return -1;
	
	if (!section || !element || *section==0 || *element==0)
		return -1;
	if (!value || strlen(section) + strlen(element) + strlen(value) + 16 >= BUFFER_SIZE) return -1;

	cfg->fd = sceIoOpen( cfg->name, PSP_O_RDWR | PSP_O_CREAT, 0777 );
	if (cfg->fd < 0) return -1;
	resetReadState();
	debuglog("cfgSetString: '%s' '%s' '%s'\n", section, element, value);

	if (!cfgElementFind( cfg, section ))
	{
		if (readError) { sceIoClose(cfg->fd); resetReadState(); return -1; }
		debuglog("            : section not found, appending to file.\n");
		if (strchr(value,' ')!=0)
		{
			sprintf(buffer, "\n[%s]\n%s = \"%s\"\n", section, element, value);
		}
		else
		{
			sprintf(buffer, "\n[%s]\n%s = %s\n", section, element, value);
		}
		int fpos = sceIoLseek32( cfg->fd, 0, SEEK_END );
		debuglog("            : writing at (%i) %i bytes\n", fpos, strlen(buffer));
		if (fpos < 0 || sceIoWrite( cfg->fd, buffer, strlen(buffer) ) != (int)strlen(buffer)) {
			sceIoClose(cfg->fd); resetReadState(); return -1;
		}
		sceIoLseek32( cfg->fd, cfg->fpos+bufferSize, SEEK_SET );
		
		//Flush readbuffer!
		bufferSize = 0;
		bufferPos = 0;
		if (sceIoClose( cfg->fd ) < 0) return -1;
		if (changed) *changed = 1;
		return 0;
	}

	char* line;
	int fpos = cfg->fpos;
	int skipline = 0;
	int lastfpos = fpos;
	while((line=readLine(cfg))!=0)
	{
		char name[64];
		if (sscanf(line,"\\s%c",name)==0)
		{
			fpos = cfg->fpos;
			continue;
		}
		if (isSectionLine(line))
		{
			break;
		}
		
		line = strtok( line, ";#" );
		char lvalue[128];
		if (line && elementNameFits(line) && sscanf(line,"%63s\\*=%127s", name, lvalue)==2)
		{
			if (strcasecmp( name, element )==0)
			{
				if (strcmp( value, lvalue )==0)
				{
					debuglog("            : element already set. Nothing done.\n");
					int closeResult = sceIoClose(cfg->fd);
					resetReadState();
					return closeResult < 0 ? -1 : 0;
				}
				
				skipline = 1;
				debuglog("            : found element (%i - %i)\n", fpos, cfg->fpos);
				break;
			}
		}
		
		fpos = cfg->fpos;
		lastfpos = fpos;
	}
	if (readError) { sceIoClose(cfg->fd); resetReadState(); return -1; }

	int toread;
	int endpos = sceIoLseek32(cfg->fd, 0, SEEK_END);
	int sourcepos;
	int needLeadingNewline = 0;
	if (endpos < 0) { sceIoClose(cfg->fd); resetReadState(); return -1; }
	if (skipline==1)
	{
		sourcepos = sceIoLseek32( cfg->fd, cfg->fpos, SEEK_SET );
	}
	else
	{
		if (fpos>lastfpos) fpos = lastfpos;
		if (fpos == endpos && endpos > 0)
		{
			char lastChar = 0;
			if (sceIoLseek32( cfg->fd, endpos - 1, SEEK_SET ) < 0 ||
				sceIoRead( cfg->fd, &lastChar, 1 ) != 1)
			{
				sceIoClose(cfg->fd); resetReadState(); return -1;
			}
			if (lastChar != '\n' && lastChar != '\r')
				needLeadingNewline = 1;
		}
		sourcepos = sceIoLseek32( cfg->fd, fpos, SEEK_SET );
	}
	if (sourcepos < 0 || sourcepos > endpos) { sceIoClose(cfg->fd); resetReadState(); return -1; }
	toread = endpos - sourcepos;

	if (strchr(value,' ')!=0)
	{
		sprintf(buffer, "%s%s = \"%s\"\n", needLeadingNewline ? "\n" : "", element, value);
	}
	else
	{
		sprintf(buffer, "%s%s = %s\n", needLeadingNewline ? "\n" : "", element, value);
	}

	int readpos;
	int blen = strlen(buffer);
	while (toread>0)
	{
		int target = toread < BUFFER_SIZE ? toread : BUFFER_SIZE;
		int chunk = 0;
		while (chunk < target)
		{
			int got = sceIoRead( cfg->fd, ioScratch + chunk, target - chunk );
			if (got <= 0) { sceIoClose(cfg->fd); resetReadState(); return -1; }
			chunk += got;
		}
		readpos = sceIoLseek32( cfg->fd, 0, SEEK_CUR );
		if (readpos < 0) { sceIoClose(cfg->fd); resetReadState(); return -1; }
		debuglog("            : toread (%i) - read(%i) - rpos(%i)\n", toread, chunk, readpos);
		toread -= chunk;
		if (sceIoLseek32( cfg->fd, fpos, SEEK_SET ) < 0) { sceIoClose(cfg->fd); resetReadState(); return -1; }
		int write = BUFFER_SIZE-blen;
		if (write>chunk) write = chunk;
		debuglog("            : towrite (%i) - write(%i) - wpos(%i)\n", blen+write, write, fpos);
		memcpy( buffer+blen, ioScratch, write );
		if (sceIoWrite( cfg->fd, buffer, blen+write ) != blen+write) { sceIoClose(cfg->fd); resetReadState(); return -1; }
		memcpy( buffer, ioScratch + write, chunk-write );
		blen = chunk-write;
		fpos = sceIoLseek32( cfg->fd, 0, SEEK_CUR );
		if (fpos < 0 || sceIoLseek32( cfg->fd, readpos, SEEK_SET ) < 0) { sceIoClose(cfg->fd); resetReadState(); return -1; }
	}
	if (toread != 0 || sceIoLseek32(cfg->fd, fpos, SEEK_SET) < 0 ||
		sceIoWrite( cfg->fd, buffer, blen ) != blen) { sceIoClose(cfg->fd); resetReadState(); return -1; }

	//Flush readbuffer!
	bufferSize = 0;
	bufferPos = 0;
	if (sceIoClose( cfg->fd ) < 0) return -1;
	if (fpos + blen < endpos && trimWorkingFile(cfg->name, fpos + blen) < 0) return -1;
	if (changed) *changed = 1;
	return 0;
}

int cfgSetEntries(cfgFile* cfg, const cfgEntry* entries, int count)
{
	char temporary[128], backup[128];
	cfgFile working;
	int i, source, destination, nread, rc, result = -1;
	int anyChanged = 0;
	setSaveError(0, 0);
	if (!cfg || !entries || count <= 0) { setSaveError(1, -1); return -1; }
	if (strlen(cfg->name) + 8 >= sizeof(temporary)) { setSaveError(1, -2); return -1; }
	for (i = 0; i < count; i++) {
		if (!entries[i].section || !entries[i].element || !entries[i].value ||
			entries[i].section[0] == '\0' || entries[i].element[0] == '\0' ||
			strlen(entries[i].section) + strlen(entries[i].element) + strlen(entries[i].value) + 16 >= BUFFER_SIZE) {
			setSaveError(1, -3);
			return -1;
		}
	}
	if (appendSuffix(temporary, sizeof(temporary), cfg->name, ".tmp") < 0 ||
		appendSuffix(backup, sizeof(backup), cfg->name, ".bak") < 0) {
		setSaveError(1, -4);
		return -1;
	}
	/* Protect any non-empty backup; remove stale 0-byte .bak left by an aborted save. */
	rc = checkAndClearStaleFile(backup, 1);
	if (rc < 0) { setSaveError(2, rc); return -1; }
	rc = checkAndClearStaleFile(temporary, 0);
	if (rc < 0) { setSaveError(3, rc); return -1; }
	source = sceIoOpen(cfg->name, PSP_O_RDONLY, 0);
	if (source < 0) { setSaveError(3, source); return -1; }
	destination = sceIoOpen(temporary, PSP_O_WRONLY | PSP_O_CREAT | PSP_O_EXCL, 0777);
	if (destination < 0) { setSaveError(4, destination); sceIoClose(source); return -1; }
	while ((nread = sceIoRead(source, ioScratch, sizeof(ioScratch))) > 0) {
		int written = sceIoWrite(destination, ioScratch, nread);
		if (written != nread) { setSaveError(5, written < 0 ? written : -1); nread = -1; break; }
	}
	if (nread < 0 && lastSaveStep == 0) setSaveError(5, nread);
	if ((rc = sceIoClose(source)) < 0) { if (lastSaveStep == 0) setSaveError(5, rc); nread = -1; }
	if ((rc = sceIoClose(destination)) < 0) { if (lastSaveStep == 0) setSaveError(5, rc); nread = -1; }
	if (nread < 0) goto cleanup;
	memset(&working, 0, sizeof(working));
	strcpy(working.name, temporary);
	for (i = 0; i < count; i++) {
		int entryChanged = 0;
		rc = cfgSetStringWorking(&working, entries[i].section, entries[i].element, entries[i].value, &entryChanged);
		if (rc != 0) {
			setSaveError(6, rc);
			goto cleanup;
		}
		if (entryChanged) anyChanged = 1;
	}
	if (!anyChanged) {
		result = 0;
		goto cleanup;
	}
	rc = sceIoRename(cfg->name, backup);
	if (rc < 0) { setSaveError(7, rc); goto cleanup; }
	rc = sceIoRename(temporary, cfg->name);
	if (rc < 0) {
		setSaveError(8, rc);
		/* Keep the backup if the rollback fails. */
		sceIoRename(backup, cfg->name);
		goto cleanup;
	}
	result = 0;
	sceIoRemove(backup);
cleanup:
	sceIoRemove(temporary);
	resetReadState();
	return result;
}

int cfgSetString(cfgFile* cfg, const char* section, const char* element, const char* value)
{
	cfgEntry entry = { section, element, value };
	return cfgSetEntries(cfg, &entry, 1);
}
/*
int		cfgSetFloat( cfgFile* cfg, const char* section, const char* element, float value )
{
	return cfgSetString( cfg, section, element, ftoa(value,6) );
}
*/
int		cfgSetInt( cfgFile* cfg, const char* section, const char* element, int value )
{
	char svalue[64];
	sprintf(svalue, "%i", value);
	return cfgSetString( cfg, section, element, svalue );
}

#endif
