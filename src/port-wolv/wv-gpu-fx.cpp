#include <SDL3/SDL_filesystem.h>
#include <SDL3/SDL_timer.h>
#include "port-wolv/wv-gpu-fx.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>

namespace Fx {
namespace {
struct Params { float viewport_time[4]; float lightning[4]; float image_rect[4]; };
constexpr SDL_GPUTextureFormat kColor = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
constexpr SDL_GPUTextureFormat kDepth = SDL_GPU_TEXTUREFORMAT_D32_FLOAT;
// Conservative hand-fit regions for the launcher portrait, in wallpaper UV. Separate pieces keep the
// negative spaces between the arms and torso open and deliberately stop before the fists/claws.
static constexpr ImVec2 kHead[] = {{0.46354f, 0.10417f}, {0.47917f, 0.06759f}, {0.50260f, 0.04954f}, {0.54167f, 0.05463f}, {0.57240f, 0.09815f}, {0.55990f, 0.20046f}, {0.54688f, 0.28472f}, {0.52344f, 0.31528f}, {0.46875f, 0.25463f}};
static constexpr ImVec2 kTorso[] = {{0.38021f, 0.25093f}, {0.46354f, 0.22222f}, {0.52604f, 0.28241f}, {0.56250f, 0.31250f}, {0.54948f, 0.46250f}, {0.51432f, 0.59722f}, {0.51562f, 0.69444f}, {0.34115f, 0.69907f}, {0.36198f, 0.56944f}, {0.35417f, 0.42361f}};
static constexpr ImVec2 kLeftArm[] = {{0.40365f, 0.30093f}, {0.38542f, 0.25139f}, {0.35547f, 0.25926f}, {0.32292f, 0.31019f}, {0.31510f, 0.35741f}, {0.28125f, 0.43565f}, {0.25365f, 0.46759f}, {0.20833f, 0.62037f}, {0.19010f, 0.65741f}, {0.19271f, 0.71296f}, {0.22682f, 0.73148f}, {0.24740f, 0.69444f}, {0.24740f, 0.63426f}, {0.30990f, 0.50926f}, {0.35677f, 0.45741f}, {0.38802f, 0.38148f}};
static constexpr ImVec2 kRightArm[] = {{0.54948f, 0.30000f}, {0.58854f, 0.33287f}, {0.59635f, 0.39954f}, {0.58333f, 0.43704f}, {0.59896f, 0.49306f}, {0.61458f, 0.51852f}, {0.65104f, 0.61620f}, {0.66927f, 0.61343f}, {0.69792f, 0.65278f}, {0.69010f, 0.69444f}, {0.65365f, 0.71296f}, {0.63281f, 0.65278f}, {0.57812f, 0.60185f}, {0.54167f, 0.50000f}};
static constexpr ImVec2 kLegs[] = {{0.34375f, 0.67130f}, {0.51302f, 0.67130f}, {0.57812f, 0.77315f}, {0.62500f, 0.87037f}, {0.65365f, 1.00000f}, {0.57292f, 1.00000f}, {0.54427f, 0.93056f}, {0.44010f, 0.83102f}, {0.39844f, 0.87963f}, {0.35938f, 1.00000f}, {0.27083f, 1.00000f}, {0.30469f, 0.81019f}};
struct MatteSample { bool inside; float edge; };
MatteSample SampleMatte(float u,float v) {
 bool in=false;float edge=1.0f;
 auto contour=[&](const ImVec2* p,size_t n){bool hit=false;for(size_t i=0,j=n-1;i<n;j=i++){
  const float ax=p[j].x,ay=p[j].y,bx=p[i].x,by=p[i].y;
  if(((ay>v)!=(by>v))&&(u<(bx-ax)*(v-ay)/(by-ay)+ax))hit=!hit;
  const float dx=bx-ax,dy=by-ay,q=std::clamp(((u-ax)*dx+(v-ay)*dy)/(dx*dx+dy*dy),0.0f,1.0f);
  edge=std::min(edge,std::hypot(u-(ax+dx*q),v-(ay+dy*q)));
 }in=in||hit;};
 contour(kHead,std::size(kHead));contour(kTorso,std::size(kTorso));contour(kLeftArm,std::size(kLeftArm));contour(kRightArm,std::size(kRightArm));contour(kLegs,std::size(kLegs));
 return {in,edge};
}
uint8_t MatteCoverage(float u,float v){const auto s=SampleMatte(u,v);return s.inside?static_cast<uint8_t>(std::clamp(s.edge/.0025f,0.0f,1.0f)*255.0f):0;}
bool InSafeSurface(float u,float v){const auto s=SampleMatte(u,v);return s.inside&&s.edge>.013f;}
}

SDL_GPUTexture* GpuScene::Texture2D(SDL_GPUTextureFormat format,uint32_t w,uint32_t h,SDL_GPUTextureUsageFlags usage) {
 SDL_GPUTextureCreateInfo ci{}; ci.type=SDL_GPU_TEXTURETYPE_2D; ci.format=format; ci.usage=usage; ci.width=w; ci.height=h; ci.layer_count_or_depth=1; ci.num_levels=1; ci.sample_count=SDL_GPU_SAMPLECOUNT_1; return SDL_CreateGPUTexture(m_device,&ci);
}
SDL_GPUTexture* GpuScene::Upload2D(SDL_GPUTextureFormat format,uint32_t w,uint32_t h,const void* pixels,size_t bytes) {
 auto* tex=Texture2D(format,w,h,SDL_GPU_TEXTUREUSAGE_SAMPLER); if(!tex)return nullptr;
 SDL_GPUTransferBufferCreateInfo ti{};ti.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;ti.size=static_cast<uint32_t>(bytes); auto* transfer=SDL_CreateGPUTransferBuffer(m_device,&ti);if(!transfer){SDL_ReleaseGPUTexture(m_device,tex);return nullptr;}
 void* mapped=SDL_MapGPUTransferBuffer(m_device,transfer,false);if(!mapped){SDL_ReleaseGPUTransferBuffer(m_device,transfer);SDL_ReleaseGPUTexture(m_device,tex);return nullptr;}std::memcpy(mapped,pixels,bytes);SDL_UnmapGPUTransferBuffer(m_device,transfer);
 auto* cmd=SDL_AcquireGPUCommandBuffer(m_device);auto* pass=SDL_BeginGPUCopyPass(cmd);SDL_GPUTextureTransferInfo src{};src.transfer_buffer=transfer;src.pixels_per_row=w;src.rows_per_layer=h;SDL_GPUTextureRegion dst{};dst.texture=tex;dst.w=w;dst.h=h;dst.d=1;SDL_UploadToGPUTexture(pass,&src,&dst,false);SDL_EndGPUCopyPass(pass);if(!SDL_SubmitGPUCommandBuffer(cmd)){SDL_ReleaseGPUTransferBuffer(m_device,transfer);SDL_ReleaseGPUTexture(m_device,tex);return nullptr;}SDL_ReleaseGPUTransferBuffer(m_device,transfer);return tex;
}

bool GpuScene::LoadShaders(){
 const char* base=SDL_GetBasePath();if(!base)return false;std::string dir(base);auto load=[&](const char* n,std::vector<uint32_t>& out){std::ifstream f(dir+n,std::ios::binary|std::ios::ate);if(!f)return false;const std::streamoff sz=f.tellg();if(sz<=0||sz%4)return false;const size_t bytes=static_cast<size_t>(sz);out.resize(bytes/4);f.seekg(0);f.read(reinterpret_cast<char*>(out.data()),static_cast<std::streamsize>(bytes));return f.good();};return load("WolverineVolFog.vert.spv",m_spv_vert)&&load("WolverineVolFog.frag.spv",m_spv_frag);
}
bool GpuScene::Init(SDL_GPUDevice* d,SDL_Window* w,const uint8_t* rgba,int iw,int ih){
 m_device=d;m_window=w;m_image_w=static_cast<uint32_t>(iw);m_image_h=static_cast<uint32_t>(ih);if(!d||!w||!rgba||iw<2||ih<2||!LoadShaders())return false;
 m_scene=Upload2D(kColor,m_image_w,m_image_h,rgba,static_cast<size_t>(iw)*ih*4);if(!m_scene)return false;
 constexpr uint32_t mw=512,mh=288;std::vector<uint8_t> matte(mw*mh*4);m_matte_cpu.resize(mw*mh);for(uint32_t y=0;y<mh;y++)for(uint32_t x=0;x<mw;x++){uint8_t v=MatteCoverage((x+.5f)/mw,(y+.5f)/mh);size_t i=(size_t(y)*mw+x);m_matte_cpu[i]=v;matte[i*4]=matte[i*4+1]=matte[i*4+2]=matte[i*4+3]=v;}m_matte=Upload2D(kColor,mw,mh,matte.data(),matte.size());if(!m_matte)return false;
 constexpr uint32_t ns=32;std::vector<uint8_t> noise(ns*ns*ns*4);std::random_device rd;std::mt19937 gen(rd());std::uniform_int_distribution<int> byte(0,255);for(size_t i=0;i<noise.size();i+=4){uint8_t n=static_cast<uint8_t>(byte(gen));noise[i]=noise[i+1]=noise[i+2]=n;noise[i+3]=255;}SDL_GPUTextureCreateInfo ni{};ni.type=SDL_GPU_TEXTURETYPE_3D;ni.format=kColor;ni.usage=SDL_GPU_TEXTUREUSAGE_SAMPLER;ni.width=ns;ni.height=ns;ni.layer_count_or_depth=ns;ni.num_levels=1;ni.sample_count=SDL_GPU_SAMPLECOUNT_1;m_noise=SDL_CreateGPUTexture(d,&ni);if(!m_noise)return false;
 SDL_GPUTransferBufferCreateInfo ti{};ti.usage=SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;ti.size=static_cast<uint32_t>(noise.size());auto* tb=SDL_CreateGPUTransferBuffer(d,&ti);if(!tb)return false;void* map=SDL_MapGPUTransferBuffer(d,tb,false);if(!map){SDL_ReleaseGPUTransferBuffer(d,tb);return false;}std::memcpy(map,noise.data(),noise.size());SDL_UnmapGPUTransferBuffer(d,tb);auto* cc=SDL_AcquireGPUCommandBuffer(d);auto* cp=SDL_BeginGPUCopyPass(cc);SDL_GPUTextureTransferInfo si{};si.transfer_buffer=tb;si.pixels_per_row=ns;si.rows_per_layer=ns;SDL_GPUTextureRegion sr{};sr.texture=m_noise;sr.w=ns;sr.h=ns;sr.d=ns;SDL_UploadToGPUTexture(cp,&si,&sr,false);SDL_EndGPUCopyPass(cp);bool ok=SDL_SubmitGPUCommandBuffer(cc);SDL_ReleaseGPUTransferBuffer(d,tb);if(!ok)return false;
 SDL_GPUSamplerCreateInfo sci{};sci.min_filter=SDL_GPU_FILTER_LINEAR;sci.mag_filter=SDL_GPU_FILTER_LINEAR;sci.mipmap_mode=SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;sci.address_mode_u=sci.address_mode_v=sci.address_mode_w=SDL_GPU_SAMPLERADDRESSMODE_REPEAT;m_sampler=SDL_CreateGPUSampler(d,&sci);if(!m_sampler)return false;
 SDL_GPUShaderCreateInfo vi{};vi.code=reinterpret_cast<const Uint8*>(m_spv_vert.data());vi.code_size=m_spv_vert.size()*4;vi.entrypoint="main";vi.format=SDL_GPU_SHADERFORMAT_SPIRV;vi.stage=SDL_GPU_SHADERSTAGE_VERTEX;auto* vs=SDL_CreateGPUShader(d,&vi);SDL_GPUShaderCreateInfo fi{};fi.code=reinterpret_cast<const Uint8*>(m_spv_frag.data());fi.code_size=m_spv_frag.size()*4;fi.entrypoint="main";fi.format=SDL_GPU_SHADERFORMAT_SPIRV;fi.stage=SDL_GPU_SHADERSTAGE_FRAGMENT;fi.num_samplers=3;fi.num_uniform_buffers=1;auto* fs=SDL_CreateGPUShader(d,&fi);if(!vs||!fs){if(vs)SDL_ReleaseGPUShader(d,vs);if(fs)SDL_ReleaseGPUShader(d,fs);return false;}
 SDL_GPUColorTargetDescription ct{};ct.format=kColor;SDL_GPUGraphicsPipelineCreateInfo pi{};pi.vertex_shader=vs;pi.fragment_shader=fs;pi.primitive_type=SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;pi.rasterizer_state.enable_depth_clip=true;pi.depth_stencil_state.enable_depth_write=true;pi.depth_stencil_state.enable_depth_test=true;pi.depth_stencil_state.compare_op=SDL_GPU_COMPAREOP_ALWAYS;pi.target_info.num_color_targets=1;pi.target_info.color_target_descriptions=&ct;pi.target_info.has_depth_stencil_target=true;pi.target_info.depth_stencil_format=kDepth;m_pipeline=SDL_CreateGPUGraphicsPipeline(d,&pi);SDL_ReleaseGPUShader(d,vs);SDL_ReleaseGPUShader(d,fs);if(!m_pipeline)return false;
 m_rng.seed(static_cast<uint32_t>(SDL_GetPerformanceCounter() ^ std::random_device{}()));std::exponential_distribution<float> wait(0.24f);m_next_bolt=wait(m_rng);m_surface_drops.assign(112, SurfaceDrop{});return Resize(1600,900);
}

bool GpuScene::Resize(int w,int h){if(!m_device||w<1||h<1)return false;uint32_t nw=static_cast<uint32_t>(w),nh=static_cast<uint32_t>(h);if(m_color&&m_depth&&nw==m_w&&nh==m_h)return true;if(m_color)SDL_ReleaseGPUTexture(m_device,m_color);if(m_depth)SDL_ReleaseGPUTexture(m_device,m_depth);m_color=Texture2D(kColor,nw,nh,SDL_GPU_TEXTUREUSAGE_COLOR_TARGET|SDL_GPU_TEXTUREUSAGE_SAMPLER);SDL_GPUTextureCreateInfo di{};di.type=SDL_GPU_TEXTURETYPE_2D;di.format=kDepth;di.usage=SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;di.width=nw;di.height=nh;di.layer_count_or_depth=1;di.num_levels=1;di.sample_count=SDL_GPU_SAMPLECOUNT_1;m_depth=SDL_CreateGPUTexture(m_device,&di);if(!m_color||!m_depth)return false;m_w=nw;m_h=nh;return true;}

void GpuScene::MakeLightning(float now){
 auto& rng=m_rng;std::uniform_real_distribution<float> ux(.38f,.89f),uy(.08f,.50f),amp(.35f,1.f);std::exponential_distribution<float> wait(.24f);m_bolt_t=now;m_bolt_x=ux(rng);m_bolt_y=uy(rng);m_bolt_amp=amp(rng);m_bolt_seed=std::uniform_real_distribution<float>(0,65535)(rng);m_bolt_pulses[0]=0;m_bolt_pulses[1]=.04f+std::uniform_real_distribution<float>(0.0f,.13f)(rng);m_bolt_pulses[2]=.15f+std::uniform_real_distribution<float>(0.0f,.17f)(rng);m_next_bolt=now+std::max(2.0f,wait(rng));
}
void GpuScene::Render(SDL_GPUCommandBuffer* cmd,float time,int quality){if(!m_pipeline||!cmd||!m_color||!m_depth)return;if(time>=m_next_bolt)MakeLightning(time);float age=time-m_bolt_t;float pulse=0;for(float p:m_bolt_pulses)if(age>=p&&age<p+.11f)pulse=std::max(pulse,std::exp(-std::pow((age-p)*25.f,2.f))*m_bolt_amp);Params u{{float(m_w),float(m_h),time,float(quality)},{m_bolt_x,m_bolt_y,pulse,m_bolt_seed},{m_image_rect.x,m_image_rect.y,m_image_rect.z,m_image_rect.w}};SDL_PushGPUFragmentUniformData(cmd,0,&u,sizeof(u));SDL_GPUColorTargetInfo ci{};ci.texture=m_color;ci.load_op=SDL_GPU_LOADOP_CLEAR;ci.store_op=SDL_GPU_STOREOP_STORE;ci.clear_color={.01f,.015f,.024f,1};SDL_GPUDepthStencilTargetInfo di{};di.texture=m_depth;di.load_op=SDL_GPU_LOADOP_CLEAR;di.store_op=SDL_GPU_STOREOP_STORE;di.clear_depth=1;auto* pass=SDL_BeginGPURenderPass(cmd,&ci,1,&di);if(!pass)return;SDL_BindGPUGraphicsPipeline(pass,m_pipeline);SDL_GPUTextureSamplerBinding b[3]{};for(auto& x:b)x.sampler=m_sampler;b[0].texture=m_scene;b[1].texture=m_matte;b[2].texture=m_noise;SDL_BindGPUFragmentSamplers(pass,0,b,3);SDL_DrawGPUPrimitives(pass,3,1,0,0);SDL_EndGPURenderPass(pass);}

void GpuScene::DrawSurfaceDrops(ImDrawList* dl, ImVec2 p0, ImVec2 p1, float time, int quality) {
	if (!m_device || !dl || quality <= 0 || p1.y <= p0.y) return;
	const float dt = std::clamp(time - m_drop_time, 0.f, .05f);
	m_drop_time = time;
	std::uniform_real_distribution<float> unit(0.f, 1.f);
	auto rand01 = [&]() { return unit(m_rng); };
	const float width = p1.x - p0.x, height = p1.y - p0.y;
	auto point = [&](float u, float v) { return ImVec2(p0.x + u * width, p0.y + v * height); };
	const float flashAge = time - m_bolt_t;
	float flash = 0.f;
	for (float pulse : m_bolt_pulses) {
		const float t = (flashAge - pulse) * 25.f;
		if (t >= 0.f) flash = std::max(flash, m_bolt_amp * std::exp(-t * t));
	}

	for (size_t i = 0; i < m_surface_drops.size(); i += quality == 1 ? 2 : 1) {
		auto& d = m_surface_drops[i];
		if (d.age >= d.life) {
			const bool initial = d.life == 0.f;
			for (int attempt = 0; attempt < 20; ++attempt) {
				const float u = .19f + .51f * rand01(), v = .08f + .80f * rand01();
				if (!InSafeSurface(u, v)) continue;
				// Leave eyes and mouth clear. Larger beads break loose more easily.
				if (v < .29f && u > .495f && u < .565f) continue;
				const float mass = rand01();
				d = {};
				d.u = d.tailU = u;
				d.v = d.tailV = v;
				d.life = 1.6f + rand01() * 5.f;
				d.age = initial ? rand01() * d.life : 0.f;
				d.size = .00055f + mass * mass * .00185f;
				d.speed = mass < .35f ? 0.f : (.028f + mass * mass * .102f);
				d.phase = rand01() * 6.283185f;
				d.rate = 2.f + 4.f * rand01();
				break;
			}
			if (d.age >= d.life) continue;
		}
		d.age += dt;
		const float fade = std::clamp(std::min(d.age * 5.f, (d.life - d.age) * 3.f), 0.f, 1.f);
		if (fade <= 0.f) continue;
		// Surface tension pins each bead between short bursts of downhill motion.
		const float phase = d.age * d.rate + d.phase;
		const float release = std::clamp(.19f + .89f * std::sin(phase) + .28f * std::sin(phase * 2.37f), 0.f, 1.f);
		d.velocity += (release * d.speed - d.velocity) * (1.f - std::exp(-dt * 13.f));
		const float slope = (d.u < .35f ? -.36f : d.u > .57f ? .34f : 0.f) + .13f * std::sin(phase * 1.9f);
		const float dy = dt * d.velocity;
		if (dy > 0.f && InSafeSurface(d.u + slope * dy, d.v + dy)) {
			d.u += slope * dy;
			d.v += dy;
		} else if (dy > 0.f) d.age = std::max(d.age, d.life - .31f);
		const float follow = 1.f - std::exp(-dt * 5.2f);
		d.tailU += (d.u - d.tailU) * follow;
		d.tailV += (d.v - d.tailV) * follow;
		const auto pos = point(d.u, d.v);
		const auto tail = point(d.tailU, d.tailV);
		const float r = std::max(.65f, height * d.size * (.72f + .28f * fade));
		const float light = fade * std::min(1.f, .66f + .17f * std::sin(phase + 115.f * d.u) + flash * .6f);
		if (pos.y - tail.y > 1.5f * r) {
			const ImVec2 mid((tail.x + pos.x) * .5f + .36f * r * std::sin(phase), (tail.y + pos.y) * .5f);
			dl->AddLine(tail, mid, IM_COL32(178,213,235,int(42*light)), std::max(.6f,r*.27f));
			dl->AddLine(mid, pos, IM_COL32(191,224,251,int(88*light)), std::max(.75f,r*.42f));
		}
		const float ry = r * (1.f + 4.5f * d.velocity);
		// Transparent center, dark meniscus and reflected skylight on opposing edges.
		dl->AddEllipseFilled(pos, ImVec2(r,ry), IM_COL32(3,14,24,int(84*fade)), 0.f, 10);
		if (r > 1.15f)
			dl->AddEllipseFilled(ImVec2(pos.x+.12f*r,pos.y+.4f*ry), ImVec2(.75f*r,.40f*ry),
			                     IM_COL32(149,201,232,int(140*light)), 0.f, 8);
		dl->AddCircleFilled(ImVec2(pos.x-.27f*r,pos.y-.42f*ry), std::max(.56f,.34f*r),
		                   IM_COL32(237,249,255,int(252*light)), 6);
	}
}
void GpuScene::Destroy(){if(!m_device)return;if(m_pipeline)SDL_ReleaseGPUGraphicsPipeline(m_device,m_pipeline);if(m_sampler)SDL_ReleaseGPUSampler(m_device,m_sampler);for(SDL_GPUTexture* t:{m_scene,m_matte,m_noise,m_color,m_depth,m_drop})if(t)SDL_ReleaseGPUTexture(m_device,t);m_pipeline=nullptr;m_sampler=nullptr;m_scene=m_matte=m_noise=m_color=m_depth=m_drop=nullptr;m_device=nullptr;m_w=m_h=0;m_surface_drops.clear();m_matte_cpu.clear();m_spv_vert.clear();m_spv_frag.clear();}
} // namespace Fx
