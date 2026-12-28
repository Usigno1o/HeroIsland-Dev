param([switch]$Check)
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
$c=[System.Data.SqlClient.SqlConnection]::new('Data Source=lpc:.\JSQL2008;Initial Catalog=master;Integrated Security=SSPI;Application Name=IslandRegistration;Connect Timeout=3;Pooling=False')
try {
 $data=(Resolve-Path '../JSQL2008/MSSQL10_50.JSQL2008/MSSQL/DATA').Path+'\'
 $c.Open()
 $q=$c.CreateCommand()
 $q.CommandTimeout=5
 $q.CommandText="select convert(int,serverproperty('ProcessID'))"
 if("READY PID=$($q.ExecuteScalar())" -cne [IO.File]::ReadAllText((Resolve-Path '../../build/TestDatabaseStatus.txt').Path).Trim()){throw 'Wrong instance'}
 $q.CommandText='select physical_name from sys.master_files'
 $reader=$q.ExecuteReader()
 while($reader.Read()){if(!$reader.GetString(0).StartsWith($data,[StringComparison]::OrdinalIgnoreCase)){throw 'Wrong database'}}
 $reader.Close()
 $c.ChangeDatabase('GameDBArea')
 $inputData=[Console]::ReadLine() | ConvertFrom-Json
 if($inputData.name -cnotmatch '\A[a-z][a-z0-9]{3,15}\z' -or $inputData.name -match '^yxdplayerbot' -or $inputData.digest -cnotmatch '\A[a-f0-9]{40}\z'){throw 'Invalid'}
 $null=$q.Parameters.Add('@name',[Data.SqlDbType]::VarChar,32)
 $null=$q.Parameters.Add('@digest',[Data.SqlDbType]::VarChar,40)
 $q.Parameters['@name'].Value=$inputData.name
 $q.Parameters['@digest'].Value=$inputData.digest
 $tx=$c.BeginTransaction([Data.IsolationLevel]::Serializable)
 $q.Transaction=$tx
 $q.CommandText=@'
SET NOCOUNT ON;
SET XACT_ABORT ON;
IF EXISTS (SELECT 1 FROM dbo.account WITH (UPDLOCK,HOLDLOCK) WHERE UserName=@name)
 OR EXISTS (SELECT 1 FROM UserCenter.dbo.account WITH (UPDLOCK,HOLDLOCK) WHERE UserName=@name)
BEGIN SELECT 'taken'; RETURN; END;
INSERT INTO dbo.account (UserName,PassWord,SecPsw,Ip)
VALUES (@name,@digest,CONVERT(varchar(40),CRYPT_GEN_RANDOM(20),2),'127.0.0.1');
DECLARE @id int;
SET @id=SCOPE_IDENTITY();
IF @id IS NULL OR @id<=0 OR EXISTS(SELECT 1 FROM GameDB.dbo.Actor WHERE UsreID=@id)
BEGIN RAISERROR('Allocation failed',16,1); RETURN; END;
SELECT 'created';
'@
 $result=$q.ExecuteScalar()
 if($Check){
  if($result -ne 'created' -or $q.ExecuteScalar() -ne 'taken'){throw 'Duplicate check'}
  $q.CommandText=@'
DECLARE @rc int,@uid int,@v int,@t tinyint,@msg varchar(256);
EXEC @rc=dbo.PrGs_UserAreaLogin_V2 0,@name,@digest,'','','127.0.0.1','','','','',
 @t OUTPUT,@uid OUTPUT,@v OUTPUT,@msg OUTPUT,@v OUTPUT,@v OUTPUT,@v OUTPUT,@msg OUTPUT,@v OUTPUT,@v OUTPUT,@msg OUTPUT,@msg OUTPUT,@msg OUTPUT,@t OUTPUT,@t OUTPUT,@msg OUTPUT;
SELECT @rc;
'@
  if($q.ExecuteScalar() -ne 1){throw 'Login check'}
  $tx.Rollback()
  $q.Transaction=$null
  $q.CommandText='SELECT COUNT(*) FROM dbo.account WHERE UserName=@name'
  if($q.ExecuteScalar() -ne 0){throw 'Rollback check'}
  'checked'
 } elseif($result -eq 'created'){$tx.Commit();'created'}
 elseif($result -eq 'taken'){$tx.Rollback();'taken'}
 else {throw 'Unknown result'}
} catch {
 if($Check){[Console]::Error.WriteLine("check failed at line "+$_.InvocationInfo.ScriptLineNumber+" "+$_.Exception.GetType().Name)}
 exit 1
} finally {$c.Dispose()}
