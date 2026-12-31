#pragma once

#include <deque>
#include <fstream>

#include "i_net.h"
#include "MessageQueue.h"

struct PacketHeaderType;
struct save_pos_t;

class NetDemo
{
public:
	NetDemo() = default;
	~NetDemo();
	NetDemo(const NetDemo &rhs)             = delete;
	NetDemo& operator=(const NetDemo &rhs)  = delete;

	NetDemo(NetDemo&&) = default;
	NetDemo& operator=(NetDemo&&) = default;

	enum netdemo_t
	{
		CLIENT = 0x01,
		MOVIE
	};

	bool startPlaying(const std::string& filename);
	bool startRecording(const std::string& filename, netdemo_t demo_t);
	bool stopPlaying();
	bool stopRecording();
	bool pause();
	bool pauseRecording(bool forDeltas = false, int moviePauseTic = 0);
	bool resume();
	bool seekNetdemotic(int requestedNetdemotic);
	bool seekGametic(int requestedGametic);

	void writeMessages();
	void readMessages(buf_t* netbuffer);
	void capture(const buf_t* netbuffer);
	void capture(const std::basic_string<byte>& buffer);
	void capturePacketHeader(const PacketHeaderType& header);
	void writeMapChange();
	void writeIntermission();
	void moveMovieCam(const save_pos_t pos);
	void startRecordingMoviecamDeltas();

	[[nodiscard]] bool isRecording() const
	{
		return ((not isMovie() and state == NetDemo::st_recording) or
		        (isMovie() and (state == NetDemo::st_recording or
		                        state == NetDemo::st_recording_delta or isPausedRecording())));
	}

	[[nodiscard]] bool isPlaying() const    { return (state == NetDemo::st_playing); }
	[[nodiscard]] bool isPaused() const     { return (state == NetDemo::st_paused); }
	[[nodiscard]] bool isPausedRecording() const
	{
		return (state == NetDemo::st_paused_recording or state == NetDemo::st_paused_deltas_next);
	}

	[[nodiscard]] bool isInPlayback() const { return isPlaying() or isPaused(); }

	[[nodiscard]] int getSpacing() const { return streamHeader.snapshot_spacing; }

	[[nodiscard]] int getNetdemotic() const { return netdemotic; }
	[[nodiscard]] int getPauseNetdemotic() const { return pause_netdemotic; }
	[[nodiscard]] int getGametic() const    { return netdemotic + streamHeader.starting_gametic; }
	[[nodiscard]] int getMoviePauseTic() const { return movie_pause_tic; }

	[[nodiscard]] bool isMovie() const { return (streamHeader.netdemo_type == netdemo_t::MOVIE); }
	[[nodiscard]] bool isRecordingDeltas() const { return state == NetDemo::st_recording_delta; }
	[[nodiscard]] bool isPausedWaitingToRecordDeltas() const { return state == NetDemo::st_paused_deltas_next; }


	void nextTic();
	void prevTic();
	void nextSnapshot();
	void prevSnapshot();
	void nextMap();
	void prevMap();

	bool ticker(int nextPauseTic);
	[[nodiscard]] int calculateTimeElapsed() const;
	[[nodiscard]] int calculateTotalTime() const;
	[[nodiscard]] const std::vector<int> getMapChangeTimes() const;
	[[nodiscard]] const std::string &getFileName() const { return filename; }

private:

	enum netdemo_state_t
	{
		st_stopped,
		st_recording,
		st_playing,
		st_paused,
		st_paused_recording,     // MOVIE creation only
		st_paused_deltas_next,   // MOVIE creation only
		st_recording_delta       // MOVIE creation only
	};

	enum netdemo_message_t
	{
		MSG_PACKET      = 0xAA,
		MSG_SNAPSHOT,
		MSG_MAP_CHANGE,
		MSG_END_OF_NETDEMO,
		MSG_HEADER,
	};

	struct message_header_t
	{
		byte        type    { 0 };
		uint32_t    length  { 0 };
		uint32_t    gametic { 0 };

		bool Read(std::fstream& io_stream);
		bool Write(std::fstream& io_stream) const;
	};

	struct netdemo_index_entry_t
	{
		uint32_t        ticnum  { 0 };
		std::streampos  offset  { 0 };  // offset in the demo file

		netdemo_index_entry_t(uint32_t i_ticnum, std::streampos i_offset) :
		    ticnum { i_ticnum },
		    offset { i_offset }
		{
		}

		auto operator<=>(const netdemo_index_entry_t& other) const
		{
			return ticnum <=> other.ticnum;
		}
		auto operator<=>(uint32_t otherTic) const
		{
			return ticnum <=> otherTic;
		}
	};

	void cleanUp();
	void error(const std::string &message);
	void fatalError(const std::string &message);
	void reset();

	void writeLauncherSequence(buf_t *netbuffer);
	void writeConnectionSequence();

	void readSnapshotData(std::vector<byte>& buf);
	void writeSnapshotData(std::vector<byte>& buf);

	void writeChunk(const byte *data, size_t size, netdemo_message_t type);
	bool writeFileHeader();
	bool readFileHeader();
	static bool writeFormatDescription(std::fstream& io_stream);

	bool atSnapshotInterval();

	void populateMessageIndexes();

	using SnapshotVector = std::vector<netdemo_index_entry_t>;

	[[nodiscard]] SnapshotVector::const_iterator getCurrentSnapshotIter      () const;
	[[nodiscard]] SnapshotVector::const_iterator getCurrentMapIter           () const;
	[[nodiscard]] SnapshotVector::const_iterator getSnapshotForGametic       (uint32_t gameticnum) const;
	[[nodiscard]] SnapshotVector::const_iterator getSnapshotForNetdemotic    (uint32_t netdemoticnum) const;
	[[nodiscard]] SnapshotVector::const_iterator getMapLoadSnapshotForGametic(uint32_t gameticnum) const;

	[[nodiscard]] SnapshotVector::const_iterator lookupSnapshot(const SnapshotVector& i_vector, uint32_t gameticnum) const;

	bool readSnapshot(SnapshotVector::const_iterator snap);

	bool readMessageHeader(netdemo_message_t& type, uint32_t& len, uint32_t& tic);
	bool readMessagePayloadToWorkingBuffer(uint32_t len);
	void readMessageBody(buf_t *netbuffer, uint32_t len);

	static constexpr std::streamoff HEADER3_SIZE = 64;
	static constexpr std::streamoff MESSAGE_HEADER_SIZE = 9;
	static constexpr size_t         INDEX_ENTRY_SIZE = 8;

	static constexpr uint16_t SNAPSHOT_SPACING = 20 * TICRATE;

	struct netdemo_file_header_t
	{
		std::array<char, 4> identifier  { 0, 0, 0, 0};  // "ODAD"
		byte                version     { 0 };          // 4, 3, etc...

		bool Read(std::fstream& io_stream);
		bool Write(std::fstream& demofp) const;
	};

	// The following exists only for a remote chance of compatibility with old netdemos.
	// At the very least, we want to be able to make sense of the headers, but there's
	// zero guarantee of it working.  In fact, it's likely to not work because the message
	// content is almost certainly different enough to be non-functional with current
	// message body formats.
	struct netdemo_header3_t
	{
		byte                    compression             { 0 };  // type of compression used
		uint16_t                snapshot_index_size     { 0 };  // number of snapshots in the index
		uint32_t                snapshot_index_offset   { 0 };  // offset from start of the file for the index
		uint16_t                map_index_size          { 0 };  // number of maps in the mapindex
		uint32_t                map_index_offset        { 0 };  // offset from start of the file for the mapindex
		uint16_t                snapshot_spacing        { 0 };  // number of gametics between indices
		uint32_t                starting_gametic        { 0 };  // the gametic the demo starts at
		uint32_t                ending_gametic          { 0 };  // the last gametic of the demo
		std::array<byte, 36>    reserved                { 0 };  // NOLINT(readability-magic-numbers) - for future use

		bool Read(std::fstream& io_stream);
	};

	// Now for the current netdemo version.
	struct netdemo_stream_header4_t
	{
		byte        netdemo_type        { 0 };
		byte        compression         { 0 };      // type of compression used
		uint16_t    snapshot_spacing    { 0 };      // number of gametics between indices
		uint32_t    starting_gametic    { 0 };      // the gametic the demo starts at
		uint32_t    ending_gametic      { 0 };      // the last gametic of the demo
		std::string format_description;

		bool Read(buf_t& io_buf);
		bool Write(buf_t& io_buf) const;
		void Import(const netdemo_header3_t& oldHeader)
		{
			// we deliberately skip 'id' and 'reserved'.
			compression      = oldHeader.compression;
			snapshot_spacing = oldHeader.snapshot_spacing;
			starting_gametic = oldHeader.starting_gametic;
			ending_gametic   = oldHeader.ending_gametic;
			format_description.clear();
		}
	};

	netdemo_state_t state   { st_stopped };
	netdemo_state_t oldstate{ st_stopped };   // used when unpausing
	std::string     filename;
	std::fstream    demofp;

	MessageQueue    captured;
	buf_t           workingBuffer { NETDEMO_STARTUP_PACKET_SIZE };

	netdemo_file_header_t       fileHeader;
	netdemo_stream_header4_t    streamHeader;
	SnapshotVector              snapshot_index;
	SnapshotVector              map_index;

	static const std::string thisBuildDescription;

	std::vector<byte>   snapbuf         { };
	int                 netdemotic      { 0 };
	int                 pause_netdemotic{ 0 };
	int                 movie_pause_tic { 0 };
	int                 last_map_tic    { 0 };
};
