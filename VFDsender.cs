using System;
using System.Drawing;
using System.IO.Ports;

class Program
{
    const int WIDTH = 240;
    const int HEIGHT = 36;
    const int FRAME_SIZE = 1200;

    static readonly int[,] bayer4x4 = new int[,]
    {
        {  0,  8,  2, 10 },
        { 12,  4, 14,  6 },
        {  3, 11,  1,  9 },
        { 15,  7, 13,  5 }
    };

    static void Main(string[] args)
    {
        string imagePath = null;
        string portName = null;
        int thresholdAdd = 0;
        bool binaryMode = false;
        bool invertMode = false;

        //------------------------------------------------------------------
        // コマンドライン解析
        //------------------------------------------------------------------
        for (int i = 0; i < args.Length; i++)
        {
            switch (args[i])
            {
                case "-i":
                case "--image":
                    imagePath = args[++i];
                    break;

                case "-p":
                case "--port":
                    portName = args[++i];
                    break;

                case "-t":
                case "--threshold":
                    thresholdAdd = int.Parse(args[++i]);
                    break;

                case "-b":
                case "--binary":
                    binaryMode = true;
                    break;

                case "-v":
                case "--invert":
                    invertMode = true;
                    break;

                case "-h":
                case "--help":
                    ShowHelp();
                    return;
            }
        }

        if (imagePath == null || portName == null)
        {
            Console.WriteLine("エラー: -i と -p は必須です。");
            ShowHelp();
            return;
        }

        if (!System.IO.File.Exists(imagePath))
        {
            Console.WriteLine("画像ファイルがありません: " + imagePath);
            return;
        }

        //------------------------------------------------------------------
        // 画像処理
        //------------------------------------------------------------------
        byte[] raster1080 = LoadConvertImage(imagePath, thresholdAdd, binaryMode, invertMode);
        byte[] native1200 = ConvertToVFDNative(raster1080);

        //------------------------------------------------------------------
        // シリアル送信
        //------------------------------------------------------------------
        using (SerialPort sp = new SerialPort(portName, 115200))
        {
            sp.Open();
            sp.Write(new byte[] { 0xAA }, 0, 1);
            sp.Write(native1200, 0, FRAME_SIZE);

            Console.WriteLine("送信完了！");
        }
    }

    //----------------------------------------------------------------------
    static void ShowHelp()
    {
        Console.WriteLine("使用方法:");
        Console.WriteLine("  VFDsender.exe -i <image> -p <COMx> [-b] [-v] [-t val]");
        Console.WriteLine();
        Console.WriteLine("  -b, --binary        → 50%の単純2値化（文字に最適）");
        Console.WriteLine("  -v, --invert        → 白黒反転");
        Console.WriteLine("  -t, --threshold N   → ディザ/2値化の閾値調整 (-128〜128)");
        Console.WriteLine();
    }

    //----------------------------------------------------------------------
    static byte[] LoadConvertImage(string path, int thrAdd, bool binaryMode, bool invertMode)
    {
        Bitmap src = new Bitmap(path);

        // リサイズ：240×36
        Bitmap img = new Bitmap(WIDTH, HEIGHT);
        using (Graphics g = Graphics.FromImage(img))
        {
            g.DrawImage(src, 0, 0, WIDTH, HEIGHT);
        }

        // 2値化モード切り替え
        if (binaryMode)
            img = SimpleBinary(img, 128 + thrAdd);
        else
            img = OrderedDither(img, thrAdd);

        // 1bpp ラスタへ変換
        byte[] raster = ConvertBitmapTo1bpp(img);

        // 反転
        if (invertMode)
        {
            for (int i = 0; i < raster.Length; i++)
                raster[i] ^= 0xFF;
        }

        return raster;
    }

    //----------------------------------------------------------------------
    static Bitmap SimpleBinary(Bitmap img, int threshold)
    {
        int w = img.Width;
        int h = img.Height;

        Bitmap outBmp = new Bitmap(w, h);

        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                Color c = img.GetPixel(x, y);
                int gray = (c.R + c.G + c.B) / 3;

                int v = (gray >= threshold) ? 255 : 0;
                outBmp.SetPixel(x, y, Color.FromArgb(v, v, v));
            }
        }
        return outBmp;
    }

    //----------------------------------------------------------------------
    static Bitmap OrderedDither(Bitmap img, int thrAdd)
    {
        int w = img.Width;
        int h = img.Height;

        Bitmap outBmp = new Bitmap(w, h);

        for (int y = 0; y < h; y++)
        {
            for (int x = 0; x < w; x++)
            {
                Color c = img.GetPixel(x, y);
                int gray = (c.R + c.G + c.B) / 3;

                int tx = x & 3;
                int ty = y & 3;

                int threshold = bayer4x4[ty, tx] * 16 + thrAdd;
                if (threshold < 0) threshold = 0;
                if (threshold > 255) threshold = 255;

                int v = (gray > threshold) ? 255 : 0;

                outBmp.SetPixel(x, y, Color.FromArgb(v, v, v));
            }
        }
        return outBmp;
    }

    //----------------------------------------------------------------------
    static byte[] ConvertBitmapTo1bpp(Bitmap img)
    {
        byte[] raster = new byte[(WIDTH * HEIGHT) / 8];

        for (int y = 0; y < HEIGHT; y++)
        {
            for (int x = 0; x < WIDTH; x++)
            {
                Color c = img.GetPixel(x, y);
                bool white = c.R > 128;

                int idx = (y * WIDTH + x) / 8;
                int bit = 7 - (x % 8);

                if (white)
                    raster[idx] |= (byte)(1 << bit);
            }
        }
        return raster;
    }

    //----------------------------------------------------------------------
    static byte[] ConvertToVFDNative(byte[] raster)
    {
        byte[] vfd = new byte[FRAME_SIZE];

        for (int x = 0; x < WIDTH; x++)
        {
            int baseAddr = x * 5;

            for (int y = 0; y < HEIGHT; y++)
            {
                int rasterIndex = (y * WIDTH + x) / 8;
                int rasterBit = 7 - (x % 8);

                bool on = (raster[rasterIndex] & (1 << rasterBit)) != 0;

                int block = y / 8;
                int bit = 7 - (y % 8);

                if (on)
                    vfd[baseAddr + block] |= (byte)(1 << bit);
            }
        }
        return vfd;
    }
}
