// Optional host capabilities must not set PF_OutFlag_DISPLAY_ERROR_MESSAGE.
#pragma once
#include "GlassLogHost.h"

template<class T> class GlassSuite {
	SPBasicSuite* basic;
	const char* name;
	int version;
	const T* suite = nullptr;
public:
	GlassSuite(const PF_InData* in, const char* name, int version) noexcept
		: basic(in->pica_basicP), name(name), version(version)
	{
		const void* ptr = nullptr;
		const SPErr err = basic ? basic->AcquireSuite(name, version, &ptr) : kSPBadParameterError;
		if (!err && ptr) suite = static_cast<const T*>(ptr);
		else glass_log::Write(glass_log::Level::Warn, "suite unavailable: %s (version %d, error %ld)", name, version, long(err));
	}
	~GlassSuite() { if (suite) basic->ReleaseSuite(name, version); }
	GlassSuite(const GlassSuite&) = delete;
	GlassSuite& operator=(const GlassSuite&) = delete;
	const T* get() const { return suite; }
	const T* operator->() const { return suite; }
	explicit operator bool() const { return suite != nullptr; }
};
