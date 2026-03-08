// Version: v3.5.2.54
#ifndef VOICEAI_STUDIO_C_API_H
#define VOICEAI_STUDIO_C_API_H

#if defined(__WIN32) || defined(__WIN64) || defined(_WIN32)
#ifdef VAIS_API_SHARED_EXPORTING
#define VAIS_API __declspec(dllexport)
#else
#define VAIS_API __declspec(dllimport)
#endif
#elif defined(__APPLE__) || defined(__linux)
#define VAIS_API
#endif

#ifndef API_IN
#define API_IN
#endif

#ifndef API_OUT
#define API_OUT
#endif

#ifdef __cplusplus
extern "C" {
#endif

  // 获取Dll版本号
  // char ver[10]; 函数外申请数组，大小为10
  VAIS_API int getVer(char *ver);

#ifndef GET_PROGRESS_FUNC_PTR
#define GET_PROGRESS_FUNC_PTR
  // 用于获取接口调用进度的回调函数指针
  typedef void(*GET_PERCENT)(const float, void *);
  typedef void(*GetProgressFuncPtr)(const float inner_arg, void *user_arg); // inner_arg:[0,1]
#endif

  typedef struct StudioSepFrameParams {
    API_IN short *sampleData;   // PCM数组,一维
    API_IN int sampleCount;     // PCM数组长度
    API_IN int fs;              // 采样频率
    API_IN int bits;            // 量化位宽
    API_IN int *sampleIndex;    // 当前窗口帧序号序列
    API_IN int sampleIndexSize; // 帧序号数组大小，取帧数,显示窗口大小
    API_IN int start_idx;       // 帧序号数组的起始idx
    API_IN int stop_idx;        // 帧序号数组的结束idx
    API_IN int selecIndex;      // 当前选中帧的序号
    API_IN int seg_end_idx;     // 当前选区尾的序号，只在LPC频谱接口有效
  } STUDIO_CALC_SPEC_PARAMS;

  // 1-计算当前窗口语音信号的语谱图矩阵
  typedef struct _StudioSpecOpts {
    float bandWidth;         // 带宽,窄带：25-150Hz，宽带：150-450Hz
    int NFFT;                // FFT点数，最小取值与fs、winFlag、bandWidth相关
    float preCoe;            // 高频提升系数：0-0.99
    int winFlag;             // 窗函数类型: 0.Rectangle，1.Triangular，2.Bartlett，3.hanning，4.hamming，5.Blackman，6.Blackman-Harris，7.Gauss，8.Kaiser，9.Welch
    float lowDB;             // 动态范围下限0-40
    float highDB;            // 动态范围上限50-100
    float attenDB;           // 增益
    float *specDataMat;      // 语谱图矩阵，size: sampleIndexSize * NFFT/2
    int mean_spec_idx;       // 全局平均频谱的在vector中的index, set in StudioMeanSpecOptSetNew()
    int mean_spec_len;       // 全局平均频谱长度, set in StudioMeanSpecOptSetNew()
    float db_revise;         // 去均值修正, set in StudioMeanSpecOptSetNew()
    int spec_enhance_method; // 语谱图增强方法，0：不增强，1~4: 四种高频增强方法
    bool is_adaptive_spec;   // 是否采用谱图自适应
  } StudioSpecOpts;
  typedef struct _StudioSpectrogramIntervalOpts {
    int beg_idx;             // 当前图谱选区在sampleIndex数组中的起始位置（index）
    int end_idx;             // 当前图谱选区在sampleIndex数组中的结束位置（index）
    int band_width;          // 带宽,窄带：25-150Hz，宽带：150-450Hz
    int atten_db;            // 增益
    float low_db;            // 动态范围下限0-40
    float high_db;           // 动态范围上限50-100
    int spec_enhance_method; // 语谱图增强方法，0：不增强，1~4: 四种高频增强方法
  } StudioSpectrogramIntervalOpts;
  VAIS_API int StudioSpecOptsSet(float fs, bool isWide, StudioSpecOpts *ps);
  VAIS_API int StudioMeanSpecOptSetNew(STUDIO_CALC_SPEC_PARAMS *ps1, StudioSpecOpts *ps2);
  VAIS_API int StudioMeanSpecOptSetFree(StudioSpecOpts *ps2);
  VAIS_API int StudioCalcSpec(STUDIO_CALC_SPEC_PARAMS *ps1, StudioSpecOpts *ps2, StudioSpectrogramIntervalOpts *spectrogram_interval_opts_arr, int spectrogram_interval_num, bool *p_stop,
                              GET_PERCENT getPercent, void *arg1);

  // 2-计算当前窗口语音信号的能量曲线
  typedef struct _StudioEnerOpts {
    int winFlag;       // 窗函数类型: 0-9
    float win_len;     // 10-100ms,默认40ms
    int smooth_method; // 平滑方法，0：中值滤波，1：均值滤波，默认0
    float *energyArr;  // 能量曲线数组，size: sampleIndexSize
  } StudioEnerOpts;
  VAIS_API int StudioEnerOptsSet(StudioEnerOpts *ps);
  VAIS_API int StudioCalcEner(STUDIO_CALC_SPEC_PARAMS *ps1, StudioEnerOpts *ps2);
  VAIS_API int StudioCalcEner2(STUDIO_CALC_SPEC_PARAMS *ps1, float *energyArr);

  // 3-计算当前窗口语音信号的过零率曲线
  typedef struct _StudioZeroRateOpts {
    int winFlag;        // 窗函数类型: 1.矩形，2.三角，3.汉宁，4.汉明，5.布莱克曼，默认汉宁
    float win_len;      // 10-100ms,默认40ms
    float *zeroRateArr; // 过零率曲线数组，size: sampleIndexSize
  } StudioZeroRateOpts;
  VAIS_API int StudioZeroRateOptsSet(StudioZeroRateOpts *ps);
  // 计算过零率曲线全局最大最小值，仅当ps2中的win_len参数改变时触发调用
  VAIS_API int StudioZeroRateGlobalRange(STUDIO_CALC_SPEC_PARAMS *ps1, StudioZeroRateOpts *ps2, float *global_max_p, float *global_min_p);
  VAIS_API int StudioCalcZeroRate(STUDIO_CALC_SPEC_PARAMS *ps1, StudioZeroRateOpts *ps2);

  // 4-计算当前窗口语音信号的基频轨迹曲线
  typedef struct _StudioPitchTraOpts {
    int winFlag;         // 窗函数类型: 0-9
    float win_len;       // 窗长：40-100ms,必须满足:win_len >= 1000.0f / lowFrq
    float lowFrq;        // 基率下限
    float highFrq;       // 基频上限
    float pitch_method;  // 基频计算方法，0：LPC法，1：自相关法
    float *pitchTraArr;  // 基频轨迹数组，size: sampleIndexSize
    float vad_threshold; // 全局VAD阈值
  } StudioPitchTraOpts;
  VAIS_API int StudioPitchTraOptsSet(StudioPitchTraOpts *ps);
  VAIS_API int StudioPitchTraVadThresholdSet(STUDIO_CALC_SPEC_PARAMS *ps1, StudioPitchTraOpts *ps2); //设置ps2中的vad_threshold，全局参数，只与当前音频的PCM数据有关
  VAIS_API int StudioCalcPitchTra(STUDIO_CALC_SPEC_PARAMS *ps1, StudioPitchTraOpts *ps2, bool *p_stop, GET_PERCENT getPercent, void *arg1);

  // 5-计算当前窗口语音信号的5条共振峰轨迹曲线
  typedef struct _StudioFmtTraOpts {
    float preCoe;         // 高频提升系数：0-0.99
    int winFlag;          // 窗函数类型: 0-9
    float win_len;        // 窗长：10-50ms
    int lpcOrder;         // lpc阶数
    int NFFT;             // lpc频谱的FFT点数，最小值为512
    float FFN;            // 共振峰个数
    float lowFrq;         // 共振峰频率下限
    float highFrq;        // 共振峰频率上限
    float max_bandwidth;  // 最大共振峰带宽,400-1000Hz，默认700
    int lpcFlag;          // lpc算法，0: 自相关法，1: 格型法
    int fmt_method;       // 共振峰估计算法，0：求根法，1：插值法
    float *fmtTraMat;     // FFN条共振峰轨迹矩阵，size: FFN * sampleIndexSize
    int vad_method;       // VAD方法，0：基于能量，1：神经网络
    float vad_threshold;  // 全局VAD阈值
    char modelpath[1024]; // vad模型
    int *vad_arr;         // 全局VAD结果数据，StudioFmtTraVadOptsSetNew()中申请，StudioFmtTraVadOptsSetFree()中释放
    int vad_len;          // 全局VAD结果数据长度
  } StudioFmtTraOpts;
  VAIS_API int StudioFmtTraOptsSet(float fs, StudioFmtTraOpts *ps);
  VAIS_API int StudioFmtTraVadOptsSetNew(STUDIO_CALC_SPEC_PARAMS *ps1, StudioFmtTraOpts *ps2); // 设置ps2中的vad_threshold和vad_arr，全局参数，只与当前音频的PCM数据有关
  VAIS_API int StudioFmtTraVadOptsSetFree(StudioFmtTraOpts *ps2);                              // 释放ps2中的vad_arr
  VAIS_API int StudioCalcFmtTra(STUDIO_CALC_SPEC_PARAMS *ps1, StudioFmtTraOpts *ps2, bool *p_stop, GET_PERCENT getPercent, void *arg1);

  // 6-计算当前帧（光标处）或当前选区（光标间）的FFT频谱（对数功率谱）
  typedef struct _FrmSpecOpts {
    float preCoe;             // 高频提升系数：0-0.99
    int winFlag;              // 窗函数类型: 0-9
    float win_len;            // 窗口时长：10-50ms
    int NFFT;                 // 最小值：pow(2, ceil(log2(round(ps->win_len / 1000.0f * fs)))), 长时按一帧时正常固定为80ms
    float *frmSpecArr;        // 光标处功率谱,size: NFFT/2
    int interval_calc_method; // 选区计算方式：0.长时按一帧(帧长固定80ms)，1.长时平均
  } FrmSpecOpts;
  VAIS_API int FrmSpecOptsSet(int fs, FrmSpecOpts *ps);
  VAIS_API int FrmCalcSpec(STUDIO_CALC_SPEC_PARAMS *ps1, FrmSpecOpts *ps2);

  // 7-计算当前帧（光标处）或当前选区（光标间）的LPC频谱以及FFN个共振峰的频点、频率、带宽、强度
  typedef struct _FrmLpcFmtOpts {
    float preCoe;             // 高频提示系数:0-0.99
    int winFlag;              // 窗函数类型: 0-9
    float win_len;            // 窗口时长：10-50ms
    int lpcOrder;             // lpc阶数
    int NFFT;                 // lpc频谱的FFT点数，最小值为512
    int FFN;                  // 共振峰个数，1-5
    float lowFrq;             // 共振峰频率下限
    float highFrq;            // 共振峰频率上限
    float max_bandwidth;      // 最大共振峰带宽,400-1000Hz，默认700
    int lpcFlag;              // lpc算法，0: 自相关法，1: 格型法
    int fmt_method;           // 共振峰估计算法，0：求根法，1：插值法
    float frmFmtArr[20];      // 当前帧的5个共振峰的频点、频率、带宽、强度
    float *frmLpcSpecArr;     // 当前帧的lpc频谱数组，size: NFFT/2
    int interval_calc_method; // 选区计算方式：0.长时按一帧(选区中间取一帧)，1.长时平均（分帧平均）
    int *qc_vad_result_arr;   // 语音质量检测输出的vad结果，VadOutputData.vad，若输入为NULL则算法接口内计算VAD
    int qc_vad_result_len;    // 语音质量检测输出的vad长度，VadOutputData.num_frams
  } FrmLpcFmtOpts;
  VAIS_API int FrmLpcFmtOptsSet(int fs, FrmLpcFmtOpts *ps);
  VAIS_API int FrmCalcLpcFmt(STUDIO_CALC_SPEC_PARAMS *ps1, FrmLpcFmtOpts *ps2);

  // 21-光标间元音共振峰均值
  typedef struct _PhoneInfo {
    char phoneme[7]; // 音素内容
    int start_idx;   // 起始采样点index
    int stop_idx;    // 结束采样点index
  } PhoneInfo;
  typedef struct _IntervalLpcFmtMeanOpts {
    PhoneInfo *phone_arr;  // 光标间音素检索结果
    int phone_num;         // 光标间音素个数
    float preCoe;          // 高频提示系数:0-0.99
    int winFlag;           // 窗函数类型: 0-9
    float win_len;         // 窗口时长：10-50ms
    int lpcOrder;          // lpc阶数
    int NFFT;              // lpc频谱的FFT点数，最小值为512
    int FFN;               // 共振峰个数，1-5
    float lowFrq;          // 共振峰频率下限
    float highFrq;         // 共振峰频率上限
    float max_bandwidth;   // 最大共振峰带宽,400-1000Hz，默认700
    int lpcFlag;           // lpc算法，0: 自相关法，1: 格型法
    int fmt_method;        // 共振峰估计算法，0：求根法，1：插值法
    float FmtMeanArr[20];  // 光标间所有元音5个共振峰的频点、频率、带宽、强度的均值
    float *LpcSpecMeanArr; // 光标间所有元音lpc频谱均值数组，size: NFFT/2
  } IntervalLpcFmtMeanOpts;
  VAIS_API int IntervalLpcFmtMeanOptsSet(int fs, IntervalLpcFmtMeanOpts *ps);
  VAIS_API int IntervalLpcFmtMean(STUDIO_CALC_SPEC_PARAMS *ps1, IntervalLpcFmtMeanOpts *ps2);

  // 22-音频采样率转换
  // out_pcm_len = in_pcm_len * out_fs / (float)in_fs;
  VAIS_API int PcmResampleStop(); // 外部中断接口
  VAIS_API int PcmResample(short *in_sig_arr, int in_sig_len, int in_fs, short *out_sig_arr, int out_sig_len, int out_fs, GET_PERCENT getPercent = nullptr, void *arg1 = nullptr);

  // 30-高频提升
  // emph_coe: 高频提升系数，取值范围[0, 0.99]
  // pcm_out_arr：高频提升处理后的音频数据，外部申请，数组大小与pcm_in_arr相同，高频提升前后采样频率不变
  // return：
  //         0: 正常返回
  //        -1: 输入参数不合法
  VAIS_API int HighFrequencyEmphasis(short *pcm_in_arr, int pcm_in_len, float emph_coe, short *pcm_out_arr);

  // 23-全零或接近全零音频判断，抽帧判断
  VAIS_API int AllZerosDetect(short *pcm_in_short, int pcm_in_samples, bool *p_is_all_zeros);

  // 14-MOS分（PESQ）
  // 内部调用宽带噪声抑制算法接口，需要输入对应的模型
  VAIS_API int MosScorePesq(short *pcm_arr, int pcm_len, int fs, short *pcm_std_arr, int pcm_std_len, int fs_std, float *p_mos_score, char *denoise_model);

  // 15-p.563
  VAIS_API int P563Score(short *pcm_arr, int pcm_len, int fs, float *p_p563_score);

  // 26-T-distribution
  // x_arr: 输入
  // free_degree：t分布的自由度
  // y_arr：输出
  VAIS_API int TDistributionPdf(float *x_arr, int x_len, int free_degree, float *y_arr, int y_len);

  // 20-以图搜图
  typedef struct _ImageSearchImageOpts {
    PhoneInfo ref_phone;            // 参考音素信息，位于样本音频
    PhoneInfo *check_phone_arr;     // 检材音素信息数组，为检测音频
    int check_phone_num;            // 检材音素个数
    PhoneInfo similar_phone_arr[5]; // 最相似音素，位于检材音频
    int method;                     // 0: 语音特征 1：图像特征
  } ImageSearchImageOpts;
  // ps1:样本音频, ps2:检材音频
  VAIS_API int ImageSearchImage(STUDIO_CALC_SPEC_PARAMS *ps1, STUDIO_CALC_SPEC_PARAMS *ps2, ImageSearchImageOpts *ps3);

  // 25-特征音段推荐
  typedef struct _AsrUnit { // ASR结果中一个汉字的完整信息
    char consonant[8];      // 声母（辅音）
    char vowel[8];          // 韵母（元音）
    char character[8];      // 单个字
    int beg_idx;            // 声母和字的起始index
    int mid_idx;            // 声母结束、韵母开始index
    int end_idx;            // 韵母和字结束的index
  } AsrUnit;
  typedef struct _FmtInfo { // ASR结果中一个汉字的完整信息
    float freq;             // 共振峰中心频率
    float bw;               // 共振峰带宽
    float amp;              // 共振峰强度（幅度）
  } FmtInfo;
  typedef struct _FeaSegUnit {
    AsrUnit fea_seg;       // 特征音段（韵母或单字），一个AsrUnit
    int fmt_num;           // 共振峰数量，算法内部计算输出，fmt_num <= 5
    FmtInfo *fmt_info_arr; // 算法内部申请数组，size: fmt_num
  } FeaSegUnit;
  typedef struct _PhraseUnit {
    AsrUnit *phrase;       // 短语片段，多个（>=2）AsrUnit，算法内部申请数组，size: phase_size
    int phrase_size;       // 短语包含的字数（>=2）
    int fmt_num;           // 短语片段的选区平均共振峰数量，算法内部计算输出，fmt_num <= 5
    FmtInfo *fmt_info_arr; // 算法内部申请数组，size: fmt_num
  } PhraseUnit;
  typedef struct _RecomFeaSegGroup { // 一个推荐特征音段（音素或单个字）组
    bool is_phone;                   // 非音素即单字
    FeaSegUnit *wav1_fea_seg_arr;    // wav1中推荐特征音段单元列表
    int wav1_fea_seg_num;            // wav1中推荐特征音段个数
    FeaSegUnit *wav2_fea_seg_arr;    // wav2中推荐特征音段单元列表
    int wav2_fea_seg_num;            // wav2中推荐特征音段个数
    float *fea_seg_cmp_score_arr;    // wav1、wav2中推荐音段的比分，size: wav1_seg_num * wav2_seg_num
  } RecomFeaSegGroup;
  typedef struct _RecomPhraseGroup {  // 一个推荐特征音段（词、词组、句子）组
    int phrase_size;                  // 词、词组或句子的长度（字数）
    PhraseUnit *wav1_phrase_arr;      // wav1中推荐phrase单元列表, 接口内申请, size: wav1_phrase_num
    int wav1_phrase_num;              // wav1中推荐音段个数
    PhraseUnit *wav2_phrase_arr;      // wav2中推荐phrase单元列表, 接口内申请, size: wav2_phrase_num
    int wav2_phrase_num;              // wav2中推荐音段个数
    float *phrase_cmp_mean_score_arr; // wav1、wav2中推荐音段的比分(整个phrase的比分)，接口内申请, size: wav1_phrase_num * wav2_phrase_num
  } RecomPhraseGroup;
  typedef struct _RecomResult {
    RecomFeaSegGroup *recom_phon_group_arr; // 推荐音素（韵母），接口内申请的数组
    int recom_phon_group_num;
    RecomFeaSegGroup *recom_character_group_arr; // 推荐字（单个汉字），接口类申请的数组
    int recom_character_group_num;
    RecomPhraseGroup *recom_phrase_group_arr; // 推荐短语（2个或2个字以上的词、短语、句子），接口内申请的数组
    int recom_phrase_group_num;
    void *p_recom_instance;
  } RecomResult;
  typedef struct _FeaSegRecomOpts {
    short *pcm_in_short;
    int pcm_in_samples;
    int fs;
    AsrUnit *asr_unit_arr; // ASR结果
    int asr_unit_num;
  } FeaSegRecomOpts;
  // VAIS_API int FeaSegRecom_NewStop(); // 外部中断接口
  VAIS_API int FeaSegRecom_New(FeaSegRecomOpts *ps1, FeaSegRecomOpts *ps2, RecomResult *ps3, bool *p_stop = nullptr, GET_PERCENT GetPercent = nullptr, void *p_user_data = nullptr);
  VAIS_API int FeaSegRecom_Del(RecomResult *ps3); // 释放接口内申请的数组

  // 28-频率选区播放
  typedef struct _AudioFreqRangeOpts {
    int start_samp_idx; // 起始采样点index
    int stop_samp_idx;  // 结束采样点index
    int start_freq_idx; // 起始频点index
    int stop_freq_idx;  // 结束频点index
    float frame_len_ms; // 同当前语谱图的帧长
    int win_type;       // 窗函数类型，推荐参数：3
    int nfft;           // 同当前语谱图的帧长的NFFT
    short *out_pcm_arr; // 频率选区转换得到的PCM数据，外部申请数组，大小：stop_samp_idx - start_samp_idx + 1
  } AudioFreqRangeOpts;
  VAIS_API int PlayAudioFreqRange(STUDIO_CALC_SPEC_PARAMS *ps1, AudioFreqRangeOpts *ps2);

  // 17_1-频谱擦除，会改变输入的pcm数据
  typedef struct _EraseOpts {
    int start_samp_idx; // 起始采样点index
    int stop_samp_idx;  // 结束采样点index
    short *pcm_buff;    // 缓存擦除片段的PCM数据，外部申请数组，大小：stop_samp_idx - start_samp_idx + 1
    int NFFT;           // 当前语谱图的NFFT参数
    int start_freq_idx; // 起始频点index
    int stop_freq_idx;  // 结束频点index
  } EraseOpts;
  VAIS_API int SpecErase(STUDIO_CALC_SPEC_PARAMS *ps1, EraseOpts *ps2);

  // 17_2-频谱擦除撤销，会改变输入的pcm数据，还原为擦除前的数据
  typedef struct _EraseUndoOpts {
    int start_samp_idx; // 起始采样点index
    int stop_samp_idx;  // 结束采样点index
    short *pcm_buff;    // 缓存擦除片段的PCM数据，外部申请数组，大小：stop_samp_idx - start_samp_idx + 1
  } EraseUndoOpts;
  VAIS_API int SpecEraseUndo(STUDIO_CALC_SPEC_PARAMS *ps1, EraseUndoOpts *ps2);

  // 24_1-任意轨迹频谱擦除，会改变输入的pcm数据
  typedef struct _EraseV2Opts {
    int *sample_idx_arr;  // 擦除轨迹外切选框包含的抽帧idx序列，其中首尾元素分别为start_samp_idx、stop_samp_idx
    int sample_idx_size;  // 擦除轨迹外切选框包含的抽帧idx数量
    int start_freq_idx;   // 擦除轨迹外切选框起始频点index
    int stop_freq_idx;    // 擦除轨迹外切选框结束频点index
    short *pcm_buff;      // 缓存擦除片段的PCM数据，外部申请数组，大小：stop_samp_idx - start_samp_idx + 1
    float frame_len_ms;   // 帧长（ms），推荐参数：30
    float frame_shift_ms; // 帧移（ms），推荐参数：1
    int win_flag;         // 窗函数类型:1-9
    int NFFT;             // 推荐参数：512
    int *eraser_arr;      // 擦除轨迹外切选框矩阵，0表示擦除，1表示未擦除，大小：sample_idx_size*(stop_freq_idx - start_freq_idx + 1)
  } EraseV2Opts;
  VAIS_API int SpecEraseV2(STUDIO_CALC_SPEC_PARAMS *ps1, EraseV2Opts *ps2);

  // 24_2-任意轨迹频谱擦除撤销，会改变输入的pcm数据，还原为擦除前的数据
  typedef struct _EraseV2UndoOpts {
    int start_samp_idx; // 起始采样点index
    int stop_samp_idx;  // 结束采样点index
    short *pcm_buff;    // 缓存擦除片段的PCM数据，外部申请数组，大小：stop_samp_idx - start_samp_idx + 1
  } EraseV2UndoOpts;
  VAIS_API int SpecEraseV2Undo(STUDIO_CALC_SPEC_PARAMS *ps1, EraseV2UndoOpts *ps2);

  // 29-变声调节
  typedef struct _ConvertVoiceOpts {
    float pitch_coef;  // [0.2, 3]
    float timbre_coef; // [0.2, 3]
  } ConvertVoiceOpts;
  VAIS_API int ConvertVoice(short *pcm_in_arr, int pcm_in_len, int pcm_in_fs, ConvertVoiceOpts *ps1, short *pcm_out_arr, int pcm_out_len, bool *p_stop_flag, GET_PERCENT GetPercent = nullptr,
                            void *arg1 = nullptr);

  // 8-设备本底噪声分析
  typedef struct _NoiseFloorOpts {
    int NFFT;           // 默认512
    float *frmSpecArr1; // 音频文件1当前帧信号的频谱，size：NFFT / 2
    float *frmSpecArr2; // 音频文件2当前帧信号的频谱，size：NFFT / 2
  } NoiseFloorOpts;
  VAIS_API int noiseFloorAnalyze(STUDIO_CALC_SPEC_PARAMS *ps1, STUDIO_CALC_SPEC_PARAMS *ps2, NoiseFloorOpts *ps3);

  // 19-背景噪声分析
  typedef struct _BackgroundNoiseAnalyzeOpts {
    int start_idx;         // 起始采样点index
    int stop_idx;          // 结束采样点index
    int NFFT;              // 背景噪声频谱fft点数，最小值：512
    float *noise_spec_arr; // 背景噪声频谱，size: NFFT/2,取值范围：-200~0(dB)
  } BackgroundNoiseAnalyzeOpts;
  VAIS_API int BackgroundNoiseAnalyzeOptsSet(int fs, BackgroundNoiseAnalyzeOpts *ps); // 设置NFFT
  VAIS_API int BackgroundNoiseAnalyze(STUDIO_CALC_SPEC_PARAMS *ps1, BackgroundNoiseAnalyzeOpts *ps2);

  // 12-计算当前窗口语音信号的直流偏移曲线
  // DCOffsetArr size: ps1->sampleCount
  // return 0: normal return, 10110: external interrupt
  VAIS_API int DCOffsetDetect(STUDIO_CALC_SPEC_PARAMS *ps1, short *DCOffsetArr, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);

  // 18-电网频率（ENF）检测
  // 返回电网信号数组enf_sig_arr, size: ps1->sampleCount * (8000.0f / ps1->fs)
  VAIS_API int EnfDetect(STUDIO_CALC_SPEC_PARAMS *ps1, short *enf_sig_arr, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);

  // 27-拨号音检测
  typedef struct _DtmfInfo {
    char number;
    int begin_idx;
    int end_idx;
  } DtmfInfo;
  VAIS_API int DtmfDetect_New(STUDIO_CALC_SPEC_PARAMS *ps1, DtmfInfo **p_dtmf_result_arr, int *p_dtmf_result_num);
  VAIS_API int DtmfDetect_Del(DtmfInfo **p_dtmf_result_arr, int *p_dtmf_result_num);

  // 16-拼接检测
  typedef struct _SpliceOpts {
    bool splice_flag;    // ture：有拼接，false：无拼接
    int *splice_idx_arr; // 拼接点的index序列，长度：splice_num，接口内申请，接口外释放
    int splice_num;      // 拼接点的数量
  } SpliceOpts;
  VAIS_API int SpliceDetectMalloc(STUDIO_CALC_SPEC_PARAMS *ps1, SpliceOpts *ps2);
  VAIS_API int SpliceDetectFree(SpliceOpts *ps2);

  // 9-语音空白段检测
  typedef struct _SegInfor {
    int startIdx; // 空白段起始Index
    int stopIdx;  // 空白段结束Index
    int blkLenth; // 空白段长度
  } SegInfor;
  typedef struct _BlankOpts {
    bool blankFlag;    // ture：有空白段，false：无空白段
    SegInfor maxBlank; // 最大空白段信息
  } BlankOpts;
  typedef struct _AllBlankOpts {
    float min_blank_len_ms; // 最小空白段长度，低于此长度不输出，default:500
    bool blankFlag;         // ture：有空白段，false：无空白段，无空白段时返回的数组为空
    SegInfor *allBlankArr;  // 全部空白段数组，接口内部申请、外部释放
    int blankNum;           // 空白段数量
  } AllBlankOpts;
  // 只返回最大空白段
  VAIS_API int blankDetect(STUDIO_CALC_SPEC_PARAMS *ps1, BlankOpts *ps2);
  // 返回长度大于500ms的全部空白段
  VAIS_API int blankDetectNew(STUDIO_CALC_SPEC_PARAMS *ps1, AllBlankOpts *ps2, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);
  // 释放全部空白段数组
  VAIS_API int blankDetectFree(AllBlankOpts *ps);

  // 10-语音复制检测
  typedef struct _CopyDetectInOpts {
    short *pcm_arr;            // pcm数组
    int pcm_len;               // pcm数据采样点数
    int fs;                    // pcm数据采样频率
    float min_copy_seg_len_ms; // 复制片段的最小长度（ms），大于等于此长度的复制片段才会被输出
    int sort_rule;             // all_copy_group_arr排序规则，0: 时间，1: 片段长度， 2: 片段数量
    bool sort_in_asc;          // 是否升序排列
    AsrUnit *asr_unit_arr;     // ASR结果
    int asr_unit_num;          // ASR结果
    float reserved_opts[20];   // 扩展参数，按需使用
  } CopyDetectInOpts;
  typedef struct _CopySegInfo {
    int copy_seg_len; // 复制片段长度，采样点数
    int seg1_beg_idx; // 复制片段起始idx
    int seg1_end_idx; // 复制片段结束idx
    int seg2_beg_idx; // 复制片段起始idx
    int seg2_end_idx; // 复制片段结束idx
  } CopySegInfo;
  typedef struct _CopyDetectOutOpts {
    bool copy_flag;            //  ture: 有复制，false: 无复制
    int copy_times;            //  复制次数
    CopySegInfo *all_copy_arr; //  接口内申请, size: copy_times
  } CopyDetectOutOpts;
  VAIS_API int CopyDetectNew(CopyDetectInOpts *ps1, CopyDetectOutOpts *ps2, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);
  VAIS_API int CopyDetectDel(CopyDetectOutOpts *ps2);

  typedef struct _CopyGroupInfo {
    int copy_seg_len;      // 复制片段长度，采样点数
    int copy_seg_num;      // 组内复制片段数量
    int first_seg_beg_idx; // 组内第一个复制片段的起始idx
    int *seg_idx_arr;      // 接口内申请，组内所有复制片段的起始和结束idx, size: copy_seg_num * 2
  } CopyGroupInfo;
  typedef struct _CopyGroupDetectOutOpts {
    bool copy_flag;                    //  ture: 有复制，false: 无复制
    int copy_group_num;                //  复制片段组数
    CopyGroupInfo *all_copy_group_arr; //  接口内申请, size: copy_group_num
  } CopyGroupDetectOutOpts;
  VAIS_API int CopyGroupDetectNew(CopyDetectInOpts *ps1, CopyGroupDetectOutOpts *ps2, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);
  VAIS_API int CopyGroupDetectDel(CopyGroupDetectOutOpts *ps2);

  // 11-频谱范围一致性检测
  typedef struct _SpecRangeInOpts {
    short *pcm_arr;         // pcm数组
    int pcm_len;            // pcm数据采样点数
    int fs;                 // pcm数据采样频率
    bool is_higher;         // true: 将频谱范围更高的区域作为异常段, flase: 将频谱范围更低的区域作为异常段
    int frame_len_ms;       // 范围[5,40], default: 20
    int frame_shift_ms;     // 范围[30, 300], default: 50, 越大速度越快，越小精度越高
    float spec_threshold;   // default: 15
    float norm_threshold;   // 范围[0, 1], default: 0.5
    float reserved_opts[8]; // 预留参数，default: all 0
  } SpecRangeInOpts;
  typedef struct _SpecRangeSegInfo {
    int beg_idx; // 频谱异常段的起始index
    int end_idx; // 频谱异常段的结束index
  } SpecRangeSegInfo;
  typedef struct _SpecRangeOutOpts {
    bool spec_range_abnormal_flag;        // true: 频谱范围异常（不一致），false: 频谱范围无异常（一致）
    int spec_range_num;                   // 频谱异常片段数量
    SpecRangeSegInfo *all_spec_range_arr; // 接口内申请, size: spec_range_num
  } SpecRangeOutOpts;
  VAIS_API int SpecRangeDetectNew(SpecRangeInOpts *ps1, SpecRangeOutOpts *ps2, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);
  VAIS_API int SpecRangeDetectDel(SpecRangeOutOpts *ps2);

  // 13-语音采样直方图
  typedef struct _SampleHistOpts {
    int start_idx;             // 选定区间起始index
    int stop_idx;              // 选定区间结束index
    int extracted_samples_num; // 抽取统计采样点数, fs * 3
    int level;                 // 量化等级，16-65536,2的幂
    float interval_left;       // 归一化采样值区间下限
    float interval_right;      // 归一化采样值区间上限
    float *sample_hist_arr;    // 选定区间的采样直方图
    int sample_hist_len;       // 采样直方图数组长度
  } SampleHistOpts;
  // SampleHistogram()采样直方图数组长度: int((ps2.interval_right + 1) / 2 * (ps2.level - 1)) - int((ps2.interval_left + 1) / 2 * (ps2.level - 1)) + 1
  VAIS_API int SampleHistogram(STUDIO_CALC_SPEC_PARAMS *ps1, SampleHistOpts *ps2, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);
  // SampleHistogram2()采样直方图数组长度: 任意指定，大于1
  VAIS_API int SampleHistogram2(STUDIO_CALC_SPEC_PARAMS *ps1, SampleHistOpts *ps2, const bool *p_stop, GetProgressFuncPtr GetPercent, void *user_arg);

  // 31-波形透光板，波形相似度
  // waveform mask
  typedef struct _WaveformMaskInputData {
    short *pcm_arr1;      // pcm data array of wave1
    short *pcm_arr2;      // pcm data array of wave2
    int pcm_len;          // the number of samples of wave1 and wave2 must be the same
    int fs;               // the sample rates of wave1 and wave2 must be the same
    int *sample_idx_arr1; // sample indexes extracted in wave1
    int *sample_idx_arr2; // sample indexes extracted in wave2
    int sample_idx_num;   // the number of extracted sample indexes in wave1 and wave2 must be the same
  } WaveformMaskInputData;
  typedef struct _WaveformMaskOutputData {
    short *out_data_arr1; // created by caller, size: sample_idx_num in input data
    short *out_data_arr2; // created by caller, size: sample_idx_num in input data
    short *out_data_arr3; // created by caller, size: sample_idx_num in input data, the result of the direct subtraction of two waveforms
  } WaveformMaskOutputData;
  VAIS_API int WaveformMask(WaveformMaskInputData *p_input_data, WaveformMaskOutputData *p_output_data, bool *p_stop = nullptr, GET_PERCENT GetPercent = nullptr, void *p_user_data = nullptr);
  VAIS_API int WaveformSimilarity(WaveformMaskInputData *p_input_data, int compute_method, float *p_similarity_score, bool *p_stop = nullptr, GET_PERCENT GetPercent = nullptr,
                                  void *p_user_data = nullptr);
  typedef struct _WaveformCompareInputData {
    short *pcm_seg1_arr; // long array
    int pcm_seg1_len;
    short *pcm_seg2_arr; // short array
    int pcm_seg2_len;
  } WaveformCompareInputData;

  // when is_full_overlap is true, overlap_times = pcm_seg1_len - pcm_seg2_len + 1
  // when is_full_overlap is false, overlap_times =  pcm_seg1_len + pcm_seg2_len - 1
  // out_matrix_width_option = 0: extracting output, error_matrix_width of extracting output can be specified arbitrarily, but should be < overlap_times
  // out_matrix_width_option = 1: partial output, error_matrix_width of partial output can be specified arbitrarily, but should be < overlap_times
  typedef struct _WaveformCompareOptions {
    bool is_full_overlap;
    int out_matrix_width_option; // 0: extracted output, 1: partial output
    int error_matrix_height;     // number of extracted error samples, it can be specified arbitrarily, bug should be <= std::min(pcm_seg1_len, pcm_seg2_len)
    int error_matrix_width;
  } WaveformCompareOptions;
  typedef struct _AlignmentInterval {
    int seg_len;
    int seg1_beg_idx;
    int seg1_end_idx;
    int seg2_beg_idx;
    int seg2_end_idx;
  } AlignmentInterval;
  typedef struct _WaveformCompareOutputData {
    float *error_matrix;                     // created by caller. size: error_matrix_height * error_matrix_width
    float *error_curve_arr;                  // created by caller. size: error_matrix_width
    int *p_min_error_position;               // the alignment position(offset) at the minimum error
    AlignmentInterval *p_alignment_interval; // unused now, default: NULL
  } WaveformCompareOutputData;
  VAIS_API int WaveformCompare(WaveformCompareInputData *p_in_data, WaveformCompareOptions *p_opts, WaveformCompareOutputData *p_out_data, bool *p_stop = nullptr, GET_PERCENT GetPercent = nullptr,
                               void *p_user_data = nullptr);

#ifdef __cplusplus
}
#endif
#endif // VOICEAI_STUDIO_C_API_H
