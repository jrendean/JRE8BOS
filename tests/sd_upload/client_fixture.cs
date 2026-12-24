using System;
using System.IO;
using System.Collections.Generic;
using Jre8Bos.VeraFlash;
namespace Jre8Bos.SdUpload.Tests {
    public sealed class Receiver : Stream {
        readonly byte[] expected;
        readonly int fault;
        readonly Queue<byte> responses=new Queue<byte>();
        readonly List<byte> input=new List<byte>();
        readonly List<byte> contents=new List<byte>();
        byte[] saved;
        bool started,injected;
        uint checksum;
        public bool Committed,Closed,Aborted;
        public int Publications,Frames;
        public Receiver(byte[] expected,int fault) {this.expected=expected;this.fault=fault;}
        void Queue(byte[] frame) {foreach(byte value in frame)responses.Enqueue(value);}
        void Response(byte type,uint seq,byte[] payload) {
            saved=Wire.Encode(type,seq,payload);
            if(!injected && fault==1) {byte[] damaged=(byte[])saved.Clone();damaged[damaged.Length-1]^=1;injected=true;Queue(damaged);}
            else if(!injected && fault==2) {injected=true;}
            else Queue(saved);
        }
        void Next() {
            if(fault==8 && contents.Count>=256) {Done(4);return;}
            if(contents.Count==expected.Length) {
                byte[] crc=new byte[4];Wire.Put32(crc,0,fault==5?checksum^1:checksum);Response(51,(uint)expected.Length,crc);
            } else {
                int n=Math.Min(256,expected.Length-contents.Count);
                Response(49,(uint)(contents.Count+(fault==3?10:0)),new byte[]{(byte)n,(byte)(n>>8)});
            }
        }
        void Done(byte status) {
            byte[] result=new byte[5];result[0]=status;Wire.Put32(result,1,Wire.Crc(contents.ToArray(),contents.Count));Response(53,(uint)contents.Count,result);
        }
        void Accept(byte[] bytes) {
            ++Frames;
            if(Wire.Crc(bytes,bytes.Length-4)!=Wire.Get32(bytes,bytes.Length-4))throw new InvalidDataException("Client sent a bad frame CRC");
            byte type=bytes[4];uint seq=Wire.Get32(bytes,5);int n=bytes[9]|(bytes[10]<<8);
            if(type==48) {
                if(started){Queue(saved);return;}
                if(n!=8||seq!=0||Wire.Get32(bytes,11)!=(uint)expected.Length)throw new InvalidDataException("Bad START");
                checksum=Wire.Get32(bytes,15);started=true;
                if(fault==4){Done(0);return;}
                Next();
            } else if(type==50) {
                if(seq<(uint)contents.Count){Queue(saved);return;}
                if(seq!=(uint)contents.Count||n<1||n>256||contents.Count+n>expected.Length)throw new InvalidDataException("Bad DATA range");
                for(int i=0;i<n;++i){if(bytes[11+i]!=expected[contents.Count])throw new InvalidDataException("Client changed payload bytes");contents.Add(bytes[11+i]);}
                Next();
            } else if(type==52) {
                if(n!=4||seq!=(uint)expected.Length||contents.Count!=expected.Length||Wire.Get32(bytes,11)!=checksum)throw new InvalidDataException("Bad COMMIT");
                if(!Committed){Committed=true;++Publications;}
                Done((byte)(fault==7?4:0));
            } else if(type==55) {Closed=true;}
            else if(type==56) {Aborted=true;responses.Clear();Done(8);}
            else throw new InvalidDataException("Unexpected client type");
        }
        public override void Write(byte[] buffer,int offset,int count) {
            for(int i=0;i<count;++i)input.Add(buffer[offset+i]);
            while(input.Count>=11){int size=15+input[9]+256*input[10];if(input.Count<size)return;byte[] frame=input.GetRange(0,size).ToArray();input.RemoveRange(0,size);Accept(frame);}
        }
        public override int ReadByte() {if(responses.Count==0)throw new TimeoutException("Simulated lost response");return responses.Dequeue();}
        public override int Read(byte[] buffer,int offset,int count) {if(count==0)return 0;buffer[offset]=(byte)ReadByte();return 1;}
        public override void Flush() { }
        public override bool CanRead {get{return true;}}
        public override bool CanWrite {get{return true;}}
        public override bool CanSeek {get{return false;}}
        public override long Length {get{throw new NotSupportedException();}}
        public override long Position {get{throw new NotSupportedException();}set{throw new NotSupportedException();}}
        public override long Seek(long offset,SeekOrigin origin) {throw new NotSupportedException();}
        public override void SetLength(long length) {throw new NotSupportedException();}
    }
}
